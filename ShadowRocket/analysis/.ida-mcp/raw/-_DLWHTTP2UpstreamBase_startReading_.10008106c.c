// -[DLWHTTP2UpstreamBase startReading] @ 0x10008106c
void __cdecl -[DLWHTTP2UpstreamBase startReading](DLWHTTP2UpstreamBase *self, SEL a2)
{
  DLWChainSocket *v3; // x19

  if ( !-[DLWHTTP2UpstreamBase readSuspended](self, "readSuspended")
    && !-[DLWHTTP2UpstreamBase isReading](self, "isReading") )
  {
    -[DLWHTTP2UpstreamBase setIsReading:](self, "setIsReading:", 1);
    v3 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2UpstreamBase socket](self, "socket"));
    -[DLWChainSocket readDataWithTimeout:tag:](v3, "readDataWithTimeout:tag:", 0, -1.0);
    objc_release(v3);
  }
}
