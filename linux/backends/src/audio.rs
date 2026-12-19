use crate::Result;
use std::{process::Stdio, time::Duration};
use tokio::{
    io::{AsyncRead, AsyncReadExt},
    process::Command,
};
use tokio_util::sync::CancellationToken;
use zeroize::Zeroizing;

pub const SAMPLE_RATE: u32 = 16000;

/// PCM is read through a pipe, never a temporary recording file.
pub async fn capture(
    max_seconds: u64,
    max_bytes: usize,
    stop: &CancellationToken,
    cancel: &CancellationToken,
) -> Result<Zeroizing<Vec<u8>>> {
    if cancel.is_cancelled() {
        return Err("cancelled");
    }
    let mut child = Command::new("pw-record")
        .args([
            "--raw",
            "--format",
            "s16",
            "--rate",
            "16000",
            "--channels",
            "1",
            "-",
        ])
        .stdin(Stdio::null())
        .stdout(Stdio::piped())
        .stderr(Stdio::null())
        .kill_on_drop(true)
        .spawn()
        .map_err(|_| "audio-unavailable")?;
    let stdout = child.stdout.take().ok_or("audio-unavailable")?;
    let result = collect_pcm(stdout, max_seconds, max_bytes, stop, cancel).await;
    let _ = child.kill().await;
    let _ = child.wait().await;
    result
}

pub async fn collect_pcm(
    mut reader: impl AsyncRead + Unpin,
    max_seconds: u64,
    max_bytes: usize,
    stop: &CancellationToken,
    cancel: &CancellationToken,
) -> Result<Zeroizing<Vec<u8>>> {
    if !(1..=600).contains(&max_seconds) || !(46..=100_000_000).contains(&max_bytes) {
        return Err("invalid-audio");
    }
    let limit = (max_seconds as usize * SAMPLE_RATE as usize * 2).min(max_bytes - 44);
    let mut pcm = Zeroizing::new(Vec::new());
    let timer = tokio::time::sleep(Duration::from_secs(max_seconds));
    tokio::pin!(timer);
    let mut chunk = Zeroizing::new([0u8; 8192]);
    loop {
        tokio::select! {
            biased;
            _ = cancel.cancelled() => return Err("cancelled"),
            _ = stop.cancelled() => break,
            _ = &mut timer => break,
            read = reader.read(chunk.as_mut()) => {
                let count = read.map_err(|_| "audio-unavailable")?;
                if count == 0 { return Err("audio-unavailable"); }
                if pcm.len() + count > limit { return Err("audio-limit"); }
                pcm.extend_from_slice(&chunk[..count]);
            }
        }
    }
    if pcm.len() < 2 {
        return Err("invalid-audio");
    }
    // Discard an incomplete final 16-bit sample after stopping the process.
    let aligned_len = pcm.len() / 2 * 2;
    pcm.truncate(aligned_len);
    Ok(wav(&pcm))
}

pub fn wav(pcm: &[u8]) -> Zeroizing<Vec<u8>> {
    let len = pcm.len() as u32;
    let mut data = Zeroizing::new(Vec::with_capacity(pcm.len() + 44));
    data.extend_from_slice(b"RIFF");
    data.extend_from_slice(&(len + 36).to_le_bytes());
    data.extend_from_slice(b"WAVEfmt ");
    data.extend_from_slice(&16u32.to_le_bytes());
    data.extend_from_slice(&1u16.to_le_bytes());
    data.extend_from_slice(&1u16.to_le_bytes());
    data.extend_from_slice(&SAMPLE_RATE.to_le_bytes());
    data.extend_from_slice(&(SAMPLE_RATE * 2).to_le_bytes());
    data.extend_from_slice(&2u16.to_le_bytes());
    data.extend_from_slice(&16u16.to_le_bytes());
    data.extend_from_slice(b"data");
    data.extend_from_slice(&len.to_le_bytes());
    data.extend_from_slice(pcm);
    data
}

#[cfg(test)]
mod tests {
    use super::*;
    use tokio::io::AsyncWriteExt;
    #[test]
    fn wav_header_has_correct_format_and_sizes() {
        let data = wav(&[0, 0, 1, 0]);
        assert_eq!(&data[0..4], b"RIFF");
        assert_eq!(u32::from_le_bytes(data[4..8].try_into().unwrap()), 40);
        assert_eq!(u32::from_le_bytes(data[24..28].try_into().unwrap()), 16000);
        assert_eq!(u32::from_le_bytes(data[40..44].try_into().unwrap()), 4);
        assert_eq!(&data[44..], &[0, 0, 1, 0]);
    }
    #[tokio::test]
    async fn cancellation_wins_even_with_buffered_audio() {
        let cancel = CancellationToken::new();
        cancel.cancel();
        assert_eq!(
            collect_pcm(&[0u8; 16][..], 1, 1000, &CancellationToken::new(), &cancel)
                .await
                .unwrap_err(),
            "cancelled"
        );
    }
    #[tokio::test]
    async fn stream_limit_is_enforced_before_upload() {
        assert_eq!(
            collect_pcm(
                &[0u8; 64][..],
                1,
                46,
                &CancellationToken::new(),
                &CancellationToken::new()
            )
            .await
            .unwrap_err(),
            "audio-limit"
        );
    }
    #[tokio::test]
    async fn stopped_capture_returns_in_memory_wav() {
        let (reader, mut writer) = tokio::io::duplex(16);
        let stop = CancellationToken::new();
        let signal = stop.clone();
        tokio::spawn(async move {
            writer.write_all(&[0, 0, 1, 0]).await.unwrap();
            tokio::time::sleep(Duration::from_millis(20)).await;
            signal.cancel();
            tokio::time::sleep(Duration::from_millis(20)).await;
        });
        let data = collect_pcm(reader, 1, 1000, &stop, &CancellationToken::new())
            .await
            .unwrap();
        assert_eq!(&data[44..], &[0, 0, 1, 0]);
    }
}
