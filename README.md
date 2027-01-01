<div align="center">

<img src="assets/JustMoan.png" width="72" alt="">

# JustMoan

**Just Moan to type**

Offline speech-to-text for Windows and Linux. Speak into your mic and your computer turns your words into text.

[**Download for Windows**](https://github.com/built-by-dhruv/JustMoan/releases/latest/download/JustMoan-Setup.exe) &nbsp; · &nbsp; [**Download for Linux**](https://github.com/built-by-dhruv/JustMoan/releases/latest/download/JustMoan-Linux-x64.tar.gz) &nbsp; · &nbsp; [**▶ Watch the demo**](https://built-by-dhruv.github.io/JustMoan/#demo)

[![Play the JustMoan voice typing demo](assets/demo-poster.png)](https://built-by-dhruv.github.io/JustMoan/#demo)

</div>

## Start dictating

### Windows

1. Open `JustMoan-Setup.exe`, click **Install** and choose your language.
2. Click where you want to type and press <kbd>Ctrl</kbd> + <kbd>Alt</kbd> + <kbd>O</kbd>.
3. Speak when you see **Listening**. Press the same shortcut to insert your text.

### Linux

1. Extract the archive. Right-click **JustMoan** and choose **Run as a Program**.
2. Choose your language, click **Start dictation** and speak.
3. Click **Stop** → **Copy text**, then paste wherever you like.

<details>
<summary>Linux requirements and troubleshooting</summary>

You'll need Python 3.9+, Tk and ALSA recording tools. On Ubuntu or Debian, run `sudo apt install python3-tk alsa-utils`. From the extracted folder, run `./JustMoan`.

</details>

## Teach JustMoan a name

![Windows dictionary example. Correct “send it to my era” to “send it to Myra” and press Enter.](assets/learn.svg)

On Windows, open **Learn** (the graduation cap), select a transcript and edit a word or short phrase. Press **Enter**. When you see **Saved and learned**, your dictionary will apply that correction to future dictation.

## Which version should I use?

If you're looking for a Wispr Flow alternative that works offline, here's what each version does.

| Feature | Windows | Linux |
| --- | --- | --- |
| Voice typing | Types at your cursor | Copy and paste |
| Languages | 94 choices, including Hindi and Hinglish | English, Spanish, Italian, Portuguese, Hindi, Marathi and Urdu |
| Personal dictionary | Edit corrections in Learn | Unavailable |
| Speech recognition | On your computer | On your computer |

**Privacy** · Your voice stays on your computer. Windows saves encrypted transcripts you can delete in **Learn**. On Linux, copy your text before closing the window. Optional updates contact GitHub.

[Offline dictation guide](https://built-by-dhruv.github.io/JustMoan/offline-voice-typing/) · [Build from source](docs/BUILD.md) · [Release notes](https://github.com/built-by-dhruv/JustMoan/releases) · [Report a problem](https://github.com/built-by-dhruv/JustMoan/issues)

Powered by [TinyASR](https://huggingface.co/TelegramMessenger/TinyASR). Thanks to Puvol Dhruv for the speech model.
