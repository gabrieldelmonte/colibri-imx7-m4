# Typographic Conventions

## Introduction

This guide describes the typographic conventions used in the documentation of this repository. They follow the
[Typographic Conventions for the Toradex Documentation](https://developer.toradex.com/software/linux-resources/typographic-conventions-for-the-toradex-documentation).

## Command Prompts

Each command line starts with a prompt symbol that shows where the command runs:

| Symbol | Where the command runs                | Example                                         |
|--------|---------------------------------------|-------------------------------------------------|
| `$`    | Host computer, for example a Linux PC | `$ ./build.sh all`                              |
| `#`    | Module, in the Linux terminal         | `# cat /sys/class/remoteproc/remoteproc0/state` |
| `>`    | Module, in the U-Boot console         | `> bootaux ${loadaddr}`                         |
| None   | Command output                        | `offline`                                       |

Do not type the prompt symbol itself. For example:

```console
$ Command on the host computer
# Command on the module, in the Linux terminal
> Command in the U-Boot console
Command output
```

Code blocks with commands use the `console` language, so GitHub highlights the commands and not the prompts or
the output. Code blocks that only show output, such as console logs, use the `text` language.

## Placeholders

Text in angle brackets is a placeholder that must be replaced with an actual value, for example:

| Placeholder   | Meaning                                                                                      |
|---------------|----------------------------------------------------------------------------------------------|
| `<module-ip>` | IP address of the module on the local network                                                |
| `<example>`   | Name of an example: `hello_world`, `hello_world_boot`, `rpmsg_str_echo`, or `rpmsg_pingpong` |
| `<version>`   | A version, for example `v1.0.0`                                                              |

## Notes, Warnings, and Cautions

Notes give additional information, warnings point out actions that can cause problems, and cautions point out
actions that can damage the hardware:

> [!NOTE]
> Additional information.

> [!WARNING]
> An action that can cause problems, such as a module that does not boot.

> [!CAUTION]
> An action that can damage the hardware, such as a wrong voltage level on a pin.

## Next Steps

Follow the [Cortex-M4 Overview for the Colibri iMX7D](01-overview.md) guide to learn how the examples work.
