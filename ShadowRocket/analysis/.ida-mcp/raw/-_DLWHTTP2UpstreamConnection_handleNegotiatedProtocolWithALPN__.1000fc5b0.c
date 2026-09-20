// -[DLWHTTP2UpstreamConnection handleNegotiatedProtocolWithALPN:] @ 0x1000fc5b0
void __cdecl -[DLWHTTP2UpstreamConnection handleNegotiatedProtocolWithALPN:](
        DLWHTTP2UpstreamConnection *self,
        SEL a2,
        id a3)
{
  __int64 v4; // x2
  DLWHTTP2H1Simulator *v5; // x20
  DLWChainSocket *v6; // x21
  DLWBackend *v7; // x22
  NSString *v8; // x23

  if ( (unsigned int)objc_msgSend(a3, "isEqualToString:", CFSTR("h2")) )
    v4 = 1;
  else
    v4 = 2;
  -[DLWHTTP2UpstreamConnection setProtocolType:](self, "setProtocolType:", v4);
  if ( (void *)-[DLWHTTP2UpstreamConnection protocolType](self, "protocolType") == (void *)1
    && -[DLWHTTP2UpstreamConnection needsConnectionPreface](self, "needsConnectionPreface") )
  {
    -[DLWHTTP2UpstreamConnection sendConnectionPreface](self, "sendConnectionPreface");
  }
  -[DLWHTTP2UpstreamConnection setState:](self, "setState:", 4);
  -[DLWHTTP2UpstreamConnection notifyStateChange](self, "notifyStateChange");
  if ( (void *)-[DLWHTTP2UpstreamConnection protocolType](self, "protocolType") == (void *)2 )
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2UpstreamConnection h1Simulator](self, "h1Simulator"));
    v6 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2UpstreamBase socket](self, "socket"));
    v7 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2UpstreamBase backend](self, "backend"));
    v8 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2UpstreamBase host](self, "host"));
    -[DLWHTTP2H1Simulator adoptSocket:backend:forHost:port:](
      v5,
      "adoptSocket:backend:forHost:port:",
      v6,
      v7,
      v8,
      -[DLWHTTP2UpstreamBase port](self, "port"));
    objc_release(v8);
    objc_release(v7);
    objc_release(v6);
    objc_release(v5);
    -[DLWHTTP2UpstreamBase setSocket:](self, "setSocket:", 0);
    -[DLWHTTP2UpstreamBase setBackend:](self, "setBackend:", 0);
  }
  else
  {
    -[DLWHTTP2UpstreamConnection startReading](self, "startReading");
  }
}
