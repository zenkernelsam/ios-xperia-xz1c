// -[DLWXHTTP3Socket maybeHandshakeQueueStreams] @ 0x1001c8a00
void __cdecl -[DLWXHTTP3Socket maybeHandshakeQueueStreams](DLWXHTTP3Socket *self, SEL a2)
{
  DLWXHTTP3Socket *v3; // x0
  DLWXHTTP3Socket *v4; // x20
  DLWXHTTP3Socket *v5; // x21
  unsigned int v6; // w22
  DLWXHTTPSession *v7; // x19

  if ( -[DLWXHTTP3Socket h3Ready](self, "h3Ready") )
  {
    v3 = objc_retainAutoreleasedReturnValue(-[DLWXHTTP3Socket downloadSocket](self, "downloadSocket"));
    if ( !v3
      || (v4 = v3,
          v5 = objc_retainAutoreleasedReturnValue(-[DLWXHTTP3Socket downloadSocket](self, "downloadSocket")),
          v6 = -[DLWXHTTP3Socket h3Ready](v5, "h3Ready"),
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
