// -[DLWUdpTunnel matchWithRules:meta:result:block:] @ 0x1001ba530 size=0xd0
void __cdecl -[DLWUdpTunnel matchWithRules:meta:result:block:](DLWUdpTunnel *self, SEL a2, id a3, id a4, id a5, id a6)
{
  id v9; // x23
  id v10; // x19
  id v11; // x20
  id v12; // x21
  __int64 v13; // x1
  void *v14; // x22

  v9 = objc_retain(a6);
  v10 = objc_retain(a5);
  v11 = objc_retain(a4);
  v12 = objc_retain(a3);
  v14 = (void *)objc_opt_new(&OBJC_CLASS___DLWMatchContext, v13);
  objc_msgSend(v14, "setRules:", v12);
  objc_release(v12);
  objc_msgSend(v14, "setMeta:", v11);
  objc_release(v11);
  objc_msgSend(v14, "setResult:", v10);
  objc_release(v10);
  objc_msgSend(v14, "setCompletion:", v9);
  objc_release(v9);
  objc_msgSend(v14, "start");
  objc_release(v14);
}