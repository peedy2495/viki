use clap::{Arg, ArgAction, CommandFactory, FromArgMatches, Parser};
use viki_core::i18n::Locale;

#[derive(Parser)]
#[command(version)]
pub struct Options {
    #[arg(long)]
    pub demo: bool,
    #[arg(long)]
    pub provider: Option<std::path::PathBuf>,
    #[arg(long)]
    pub language: Option<String>,
    #[arg(long, default_value_t = 60, value_parser = clap::value_parser!(u64).range(1..=600))]
    pub max_seconds: u64,
}

impl Options {
    pub fn localized(locale: Locale) -> Self {
        let heading = locale.text("help.options");
        let mut command = Self::command()
            .about(locale.text("help.daemon.about"))
            .override_usage(locale.text("help.daemon.usage"))
            .help_template(locale.text("help.template"))
            .disable_help_flag(true)
            .disable_version_flag(true)
            .arg(
                Arg::new("help")
                    .short('h')
                    .long("help")
                    .action(ArgAction::Help)
                    .help(locale.text("help.help"))
                    .help_heading(heading),
            )
            .arg(
                Arg::new("version")
                    .short('V')
                    .long("version")
                    .action(ArgAction::Version)
                    .help(locale.text("help.version"))
                    .help_heading(heading),
            );
        for (name, key, value_name) in [
            ("demo", "help.demo", None),
            ("provider", "help.provider", Some("help.file-name")),
            ("language", "help.language", Some("help.language-name")),
            ("max_seconds", "help.max-seconds", Some("help.seconds-name")),
        ] {
            command = command.mut_arg(name, |arg| {
                let arg = arg.help(locale.text(key)).help_heading(heading);
                let arg = if name == "max_seconds" {
                    arg.hide_default_value(true)
                } else {
                    arg
                };
                if let Some(value_name) = value_name {
                    arg.value_name(locale.text(value_name))
                } else {
                    arg
                }
            });
        }
        match command.try_get_matches() {
            Ok(matches) => {
                Self::from_arg_matches(&matches).expect("derived daemon argument contract")
            }
            Err(error)
                if matches!(
                    error.kind(),
                    clap::error::ErrorKind::DisplayHelp | clap::error::ErrorKind::DisplayVersion
                ) =>
            {
                error.exit()
            }
            Err(_) => {
                eprintln!("vikid: {}", locale.error("invalid-arguments"));
                std::process::exit(2);
            }
        }
    }
}
