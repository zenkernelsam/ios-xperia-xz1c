// -[DLWHTTP2H1ConnectionWrapper close] @ 0x1000edeb8
void __cdecl -[DLWHTTP2H1ConnectionWrapper close](DLWHTTP2H1ConnectionWrapper *self, SEL a2)
{
  if ( !-[DLWHTTP2H1ConnectionWrapper isClosed](self, "isClosed") )
  {
    -[DLWHTTP2H1ConnectionWrapper setIsClosed:](self, "setIsClosed:", 1);
    -[DLWHTTP2UpstreamBase disconnect](self, "disconnect");
    -[DLWHTTP2H1ConnectionWrapper setIsConnected:](self, "setIsConnected:", 0);
  }
}
