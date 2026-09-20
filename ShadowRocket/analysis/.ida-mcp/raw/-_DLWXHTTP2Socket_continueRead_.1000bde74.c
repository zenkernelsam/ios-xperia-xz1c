// -[DLWXHTTP2Socket continueRead] @ 0x1000bde74
void __cdecl -[DLWXHTTP2Socket continueRead](DLWXHTTP2Socket *self, SEL a2)
{
  DLWChainSocket *v3; // x19

  if ( !-[DLWXHTTP2Socket reading](self, "reading") )
  {
    -[DLWXHTTP2Socket setReading:](self, "setReading:", 1);
    v3 = objc_retainAutoreleasedReturnValue(-[DLWXHTTP2Socket socket](self, "socket"));
    -[DLWChainSocket readDataWithTimeout:buffer:bufferOffset:maxLength:tag:](
      v3,
      "readDataWithTimeout:buffer:bufferOffset:maxLength:tag:",
      0,
      0,
      4096,
      0,
      -1.0);
    objc_release(v3);
  }
}
