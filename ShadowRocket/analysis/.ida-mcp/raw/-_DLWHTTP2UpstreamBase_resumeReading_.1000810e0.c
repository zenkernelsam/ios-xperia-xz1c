// -[DLWHTTP2UpstreamBase resumeReading] @ 0x1000810e0
void __cdecl -[DLWHTTP2UpstreamBase resumeReading](DLWHTTP2UpstreamBase *self, SEL a2)
{
  if ( -[DLWHTTP2UpstreamBase readSuspended](self, "readSuspended") )
  {
    -[DLWHTTP2UpstreamBase setReadSuspended:](self, "setReadSuspended:", 0);
    -[DLWHTTP2UpstreamBase startReading](self, "startReading");
  }
}
