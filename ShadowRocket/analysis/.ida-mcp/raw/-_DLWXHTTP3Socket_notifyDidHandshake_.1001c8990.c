// -[DLWXHTTP3Socket notifyDidHandshake] @ 0x1001c8990
void __cdecl -[DLWXHTTP3Socket notifyDidHandshake](DLWXHTTP3Socket *self, SEL a2)
{
  DLWXHTTP3Socket *v3; // x19

  -[DLWXHTTP3Socket setH3Ready:](self, "setH3Ready:", 1);
  -[DLWXHTTP3Socket setupHTTP3](self, "setupHTTP3");
  if ( -[DLWXHTTP3Socket downloadSide](self, "downloadSide") )
  {
    -[DLWXHTTPSocket setHandshaked:](self, "setHandshaked:", 1);
    v3 = objc_retainAutoreleasedReturnValue(-[DLWXHTTP3Socket parentSocket](self, "parentSocket"));
    -[DLWXHTTP3Socket maybeHandshakeQueueStreams](v3, "maybeHandshakeQueueStreams");
    objc_release(v3);
  }
  else
  {
    -[DLWXHTTP3Socket maybeHandshakeQueueStreams](self, "maybeHandshakeQueueStreams");
  }
}
