// -[DLWHTTP3Session notifyDidHandshake] @ 0x10005840c size=0x4c
void __cdecl -[DLWHTTP3Session notifyDidHandshake](DLWHTTP3Session *self, SEL a2)
{
  DLWMuxSessionDelegate *v3; // x20

  -[DLWMuxSession setHandshaked:](self, "setHandshaked:", 1);
  -[DLWHTTP3Session setupHTTP3](self, "setupHTTP3");
  v3 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession delegate](self, "delegate"));
  -[DLWMuxSessionDelegate muxSessionDidHandshake:](v3, "muxSessionDidHandshake:", self);
  objc_release(v3);
}