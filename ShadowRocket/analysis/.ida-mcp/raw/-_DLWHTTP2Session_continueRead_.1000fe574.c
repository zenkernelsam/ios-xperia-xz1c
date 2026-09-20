// -[DLWHTTP2Session continueRead] @ 0x1000fe574 size=0x84
void __cdecl -[DLWHTTP2Session continueRead](DLWHTTP2Session *self, SEL a2)
{
  DLWChainSocket *v3; // x19

  if ( !-[DLWHTTP2Session reading](self, "reading")
    && !-[DLWHTTPSession closed](self, "closed")
    && !-[DLWMuxSession readsPaused](self, "readsPaused") )
  {
    -[DLWHTTP2Session setReading:](self, "setReading:", 1);
    v3 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2Session socket](self, "socket"));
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