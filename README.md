# Just Moan to your computer

Say “I’ll be there in ten minutes” and watch the words appear in your message. Write a reply, a shopping list or the first draft of a story without typing it all out.

**[Choose your download](https://built-by-dhruv.github.io/JustMoan/)** · [Windows 10 or 11](https://github.com/built-by-dhruv/JustMoan/releases/latest/download/JustMoan-Windows-x64.zip) · [Linux](https://github.com/built-by-dhruv/JustMoan/releases/latest/download/JustMoan-Linux-x64.tar.gz)

Both downloads are for 64-bit Intel and AMD computers. No account needed. Speech recognition works offline. Your voice stays on your computer.

## Windows · speak where you type

1. Right-click the ZIP and choose **Extract All**. Keep the folder together in a place you can write to, like Documents.
2. Open **JustMoan.exe** inside the extracted folder. Pick your language and allow microphone access.
3. Click where you want your words to appear. Press **Ctrl + Alt + O** and wait for **Listening**.
4. Speak, then press the same keys to stop. Give the last words a moment to appear before switching windows.

The download is about 1.43 GB because it includes all 94 language and writing choices. Try **Hindi** for “मुझे स्कूल जाना है” or **Hinglish** for “Mujhe school jaana hai.”

**Got a name wrong?** Open the graduation cap, find the phrase, fix it and press Enter. Short corrections help with future dictation. They won’t change a message you’ve already sent.

Windows saves transcripts under your account, encrypted in `%LOCALAPPDATA%\JustMoan\Dictations`. Use the trash button in Learn to delete a recording. JustMoan starts minimized at sign-in with the microphone off. Change this in **Settings**.

## Linux · speak, copy and paste

1. Extract the download. Open the **JustMoan** folder.
2. Right-click **JustMoan** and choose **Run as a Program**, or open a terminal in that folder and run `./JustMoan`.
3. Choose a language. Click **Start dictation**, speak and click **Stop**. Choose **Copy text**, then paste with **Ctrl + V**.

This edition supports English, Spanish, Italian, Portuguese, Hindi, Marathi and Urdu. It needs Python 3.9+, Tk and ALSA recording tools. On Ubuntu or Debian, install missing tools with `sudo apt install python3-tk alsa-utils`. Windows shortcuts, automatic typing and Learn are Windows-only. Copy your text before closing the Linux window.

## Keep up to date

Turn on **Automatic updates** in Windows Settings inside JustMoan or below the Linux text box. It’s off by default. When enabled, JustMoan checks GitHub at launch and daily while open. It verifies the download against GitHub’s SHA-256 digest. Reopen the app to use the new version. Leave the folder writable and keep the app open while updating.

For manual updates, download the latest archive above and extract it into a new folder. Windows users should close the old copy before opening the new one. The standalone EXE in GitHub Releases is for updates and needs the speech files from the ZIP.

## Need help?

Try speaking into your system’s default microphone. On Windows, allow microphone access for desktop apps and try Notepad first. If the shortcut is taken, click the pencil and choose another one. [Report a problem](https://github.com/built-by-dhruv/JustMoan/issues) with your operating system and what happened. Please leave out private transcripts.

## Credits

JustMoan uses [TinyASR](https://github.com/dkaraush/tinyasr/tree/c2e03f26442ab2e4b9e14c3919a85eede2f86d84), [Telegram’s speech models](https://huggingface.co/TelegramMessenger/TinyASR/tree/0b8ad96c026b90e3d47e20fa2b3d7b0c87a68239/models) and [Silero VAD](https://github.com/snakers4/silero-vad). License files are included in each download.
