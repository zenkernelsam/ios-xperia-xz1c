// -[DLWMuxWindowSession notifyDidHandshake] @ 0x1000bcbb8 size=0x4c
void __cdecl -[DLWMuxWindowSession notifyDidHandshake](DLWMuxWindowSession *self, SEL a2)
{
  DLWMuxSessionDelegate *v3; // x0
  DLWMuxSessionDelegate *v4; // x20

  -[DLWMuxSession setHandshaked:](self, "setHandshaked:", 1);
  v3 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession delegate](self, "delegate"));
  v4 = v3;
  if ( v3 )
    -[DLWMuxSessionDelegate muxSessionDidHandshake:](v3, "muxSessionDidHandshake:", self);
  objc_release(v4);
}