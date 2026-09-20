// -[DLWV2raySession quicSocketDidDisconnect:withError:] @ 0x100143340 size=0x5c
void __cdecl -[DLWV2raySession quicSocketDidDisconnect:withError:](DLWV2raySession *self, SEL a2, id a3, id a4)
{
  id v5; // x20
  DLWMuxSessionDelegate *v6; // x21

  v5 = objc_retain(a4);
  v6 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession delegate](self, "delegate"));
  -[DLWMuxSessionDelegate muxSessionDidDisconnect:withError:](v6, "muxSessionDidDisconnect:withError:", self, v5);
  objc_release(v5);
  objc_release(v6);
}