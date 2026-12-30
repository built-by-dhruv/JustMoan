use std::io::{self, Read, Write};
use tinyasr::{Models, Session, Event};

fn emit(events: Vec<Event>) {
    for event in events {
        if let Event::Commit(words) = event {
            let mut line = String::new();
            for word in words {
                if !line.is_empty() && !word.join { line.push(' '); }
                line.push_str(&word.text);
            }
            println!("{}", line);
            io::stdout().flush().unwrap();
        }
    }
}

fn main() -> Result<(), String> {
    let mut args = std::env::args().skip(1);
    let model = args.next().ok_or("Expected model file")?;
    let lang = args.next().ok_or("Expected language code")?;
    let models = Models::load_file(model, "vad.bin")?;
    let mut session = Session::new(&models, &lang, Default::default())?;
    let mut input = io::stdin().lock();
    let mut buf = [0u8; 4096];
    let mut offset = 0;
    loop {
        let n = input.read(&mut buf[offset..]).map_err(|e| e.to_string())?;
        if n == 0 { break; }
        let len = n + offset;
        let pcm: Vec<_> = buf[..len].chunks_exact(2)
            .map(|p| i16::from_le_bytes([p[0],p[1]]) as f32 / 32768.0).collect();
        emit(session.push(&pcm));
        offset = len % 2;
        if offset != 0 { buf[0] = buf[len-1]; }
    }
    emit(session.finish());
    Ok(())
}
