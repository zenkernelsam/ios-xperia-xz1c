// -[DLWXHTTP2Socket maybeHandshakeQueueStreams] @ 0x1000be610
void __cdecl -[DLWXHTTP2Socket maybeHandshakeQueueStreams](DLWXHTTP2Socket *self, SEL a2)
{
  DLWXHTTP2Socket *v3; // x0
  DLWXHTTP2Socket *v4; // x20
  DLWXHTTP2Socket *v5; // x21
  unsigned int v6; // w22
  DLWXHTTPSession *v7; // x19

  if ( -[DLWXHTTP2Socket h2Ready](self, "h2Ready") )
  {
    v3 = objc_retainAutoreleasedReturnValue(-[DLWXHTTP2Socket downloadSocket](self, "downloadSocket"));
    if ( !v3
      || (v4 = v3,
          v5 = objc_retainAutoreleasedReturnValue(-[DLWXHTTP2Socket downloadSocket](self, "downloadSocket")),
          v6 = -[DLWXHTTP2Socket h2Ready](v5, "h2Ready"),
          objc_release(v5),
          objc_release(v4),
          v6) )
    {
      -[DLWXHTTPSocket setHandshaked:](self, "setHandshaked:", 1);
      v7 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket session](self, "session"));
      -[DLWXHTTPSession handshakeQueueStreams](v7, "handshakeQueueStreams");
      objc_release(v7);
    }
  }
}
