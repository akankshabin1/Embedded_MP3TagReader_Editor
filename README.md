MP3 Tag Reader & Editor — A Deep Dive into File Internals
The objective of this project is to read and modify metadata in MP3 files. This includes details such as the song title, artist, album, year, and genre, which are stored as ID3 tags.
It demonstrates how real-world media players and library management tools access and update song information.

Key Features:
- Reads metadata such as Title, Artist, Album, Year, Genre, and Comment
- Edits tag fields and updates the MP3 file without corrupting audio data
- Works directly at the binary level using file pointers and byte manipulation
- What I found most fascinating about this project was how a seemingly simple music file hides structured data that can be programmatically read and edited.
- It strengthened my understanding of file handling, memory layouts, and low-level data parsing in C.
