// -[DLWMessageContext postPingMessage:] @ 0x10015514c
void __cdecl -[DLWMessageContext postPingMessage:](DLWMessageContext *self, SEL a2, id a3)
{
  id v4; // x20
  DLWMessageChannel *v5; // x19

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWMessageContext pingChannel](self, "pingChannel"));
  -[DLWMessageChannel postMessage:](v5, "postMessage:", v4);
  objc_release(v4);
  objc_release(v5);
}
