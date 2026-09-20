// -[DLWSnappyStreamReader reset] @ 0x1003f4068
void __cdecl -[DLWSnappyStreamReader reset](DLWSnappyStreamReader *self, SEL a2)
{
  NSMutableData *v3; // x20

  v3 = objc_retainAutoreleasedReturnValue(-[DLWSnappyStreamReader data](self, "data"));
  -[NSMutableData setLength:](v3, "setLength:", 0);
  objc_release(v3);
  -[DLWSnappyStreamReader setChunk:](self, "setChunk:", 0);
  -[DLWSnappyStreamReader setState:](self, "setState:", 0);
}
