use clap::{Arg, ArgAction, CommandFactory, FromArgMatches, Parser, Subcommand};
use viki_core::i18n::Locale;

#[derive(Parser)]
#[command(version)]
pub struct Options {
    #[command(subcommand)]
    pub command: Action,
}

#[derive(Subcommand)]
pub enum Action {
    Start,
    Toggle,
    Dictate,
    Live,
    LiveCancel,
    Stop,
    Cancel,
    Show,
    Quit,
    Status,
    Doctor,
}

impl Options {
    pub fn localized(locale: Locale) -> Self {
        let heading = locale.text("help.options");
        let mut command = Self::command()
            .about(locale.text("help.cli.about"))
            .help_template(locale.text("help.template"))
            .subcommand_help_heading(locale.text("help.commands"))
            .subcommand_value_name(locale.text("help.command-name"))
            .disable_help_subcommand(true)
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
        for name in [
            "start",
            "toggle",
            "dictate",
            "live",
            "live-cancel",
            "stop",
            "cancel",
            "show",
            "quit",
            "status",
            "doctor",
        ] {
            command = command.mut_subcommand(name, |subcommand| {
                subcommand
                    .about(locale.text(&format!("help.{name}")))
                    .help_template(locale.text("help.template"))
                    .disable_help_flag(true)
                    .arg(
                        Arg::new("help")
                            .short('h')
                            .long("help")
                            .action(ArgAction::Help)
                            .help(locale.text("help.help"))
                            .help_heading(heading),
                    )
            });
        }
        match command.try_get_matches() {
            Ok(matches) => Self::from_arg_matches(&matches).expect("derived CLI argument contract"),
            Err(error)
                if matches!(
                    error.kind(),
                    clap::error::ErrorKind::DisplayHelp | clap::error::ErrorKind::DisplayVersion
                ) =>
            {
                error.exit()
            }
            Err(_) => {
                eprintln!("vikictl: {}", locale.error("invalid-arguments"));
                std::process::exit(2);
            }
        }
    }
}
