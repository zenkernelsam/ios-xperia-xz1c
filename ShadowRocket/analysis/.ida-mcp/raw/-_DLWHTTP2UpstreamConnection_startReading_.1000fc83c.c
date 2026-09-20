// -[DLWHTTP2UpstreamConnection startReading] @ 0x1000fc83c
void __cdecl -[DLWHTTP2UpstreamConnection startReading](DLWHTTP2UpstreamConnection *self, SEL a2)
{
  DLWChainSocket *v2; // x19

  v2 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2UpstreamBase socket](self, "socket"));
  -[DLWChainSocket readDataWithTimeout:tag:](v2, "readDataWithTimeout:tag:", 0, -1.0);
  objc_release(v2);
}
