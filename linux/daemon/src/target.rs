//! One private duplex stream per GTK focus generation. Never reconnect a session.
use std::{os::fd::OwnedFd, time::Duration};
use tokio::{
    io::{AsyncReadExt, AsyncWriteExt},
    net::UnixStream,
    sync::{mpsc, oneshot},
};
use tokio_util::sync::CancellationToken;
use viki_core::Result;
use zeroize::Zeroizing;

struct Frame {
    text: Zeroizing<String>,
    receipt: oneshot::Sender<()>,
}

#[derive(Clone)]
pub struct Target {
    send: mpsc::Sender<Frame>,
    pub lost: CancellationToken,
    pub sensitive: bool,
    pub layout: String,
}

impl Target {
    pub fn bind(sensitive: bool, layout: String) -> Result<(Self, zbus::zvariant::OwnedFd)> {
        let (mut socket, peer) = UnixStream::pair().map_err(|_| "target-changed")?;
        let fd: OwnedFd = peer.into_std().map_err(|_| "target-changed")?.into();
        let (send, mut receive) = mpsc::channel::<Frame>(1);
        let lost = CancellationToken::new();
        let closed = lost.clone();
        tokio::spawn(async move {
            let _guard = closed.clone().drop_guard();
            loop {
                let frame = tokio::select! {
                    biased;
                    _ = closed.cancelled() => break,
                    _ = socket.read_u8() => break, // EOF or unsolicited data
                    next = receive.recv() => match next { Some(f) => f, None => break },
                };
                let exchange = async {
                    socket.write_u32(frame.text.len() as u32).await?;
                    socket.write_all(frame.text.as_bytes()).await?;
                    socket.read_u8().await
                };
                tokio::select! {
                    biased;
                    _ = closed.cancelled() => break,
                    result = tokio::time::timeout(Duration::from_secs(2), exchange) => {
                        if !matches!(result, Ok(Ok(1))) { break; }
                    }
                }
                let _ = frame.receipt.send(());
            }
        });
        Ok((
            Self {
                send,
                lost,
                sensitive,
                layout,
            },
            fd.into(),
        ))
    }

    pub async fn check(&self) -> Result<()> {
        self.exchange(Zeroizing::new(String::new())).await
    }

    pub async fn exchange(&self, text: Zeroizing<String>) -> Result<()> {
        if self.sensitive || self.lost.is_cancelled() {
            return Err("target-changed");
        }
        let (receipt, result) = oneshot::channel();
        self.send
            .try_send(Frame { text, receipt })
            .map_err(|_| "target-changed")?;
        result.await.map_err(|_| "target-changed")
    }
}

pub fn representable(text: &str) -> bool {
    !text.is_empty()
        && text.len() <= 400000
        && !text
            .chars()
            .any(|c| c.is_control() || matches!(c, '\u{2028}' | '\u{2029}'))
}

#[cfg(test)]
mod tests {
    use super::*;
    #[test]
    fn only_plain_single_line_text() {
        assert!(representable("Grüße 👋 中文"));
        for value in ["", "a\nb", "\r", "\0", "\t", "\u{2028}", "\u{1b}"] {
            assert!(!representable(value));
        }
    }
    #[tokio::test]
    async fn stale_or_private_targets_never_receive_output() {
        let (private, _fd) = Target::bind(true, String::new()).unwrap();
        assert!(private.check().await.is_err());
        let (old, fd) = Target::bind(false, String::new()).unwrap();
        drop(fd);
        old.lost.cancelled().await;
        assert!(old.check().await.is_err());
    }
}
