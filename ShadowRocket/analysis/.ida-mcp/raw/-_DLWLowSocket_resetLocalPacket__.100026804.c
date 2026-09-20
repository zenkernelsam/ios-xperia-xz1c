// -[DLWLowSocket resetLocalPacket:] @ 0x100026804 size=0xdc
void __cdecl -[DLWLowSocket resetLocalPacket:](DLWLowSocket *self, SEL a2, id a3)
{
  void *v4; // x19
  _DWORD *v5; // x0
  unsigned int addr; // w8
  int v7; // w9
  DLWServer *v8; // x21
  DLWLwipRouteManager *v9; // x21

  v4 = objc_msgSend(a3, "mutableCopy");
  v5 = objc_msgSend(objc_retainAutorelease(v4), "mutableBytes");
  addr = self->local_ip.addr;
  v7 = v5[3];
  v5[3] = v5[4];
  v5[4] = self->local_ip.addr;
  if ( *((_BYTE *)v5 + 9) == 6 )
  {
    if ( addr == v7
      || (v8 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket server](self, "server")), objc_release(v8), !v8) )
    {
      v9 = objc_retainAutoreleasedReturnValue(+[DLWLwipRouteManager sharedInstance](&OBJC_CLASS___DLWLwipRouteManager, "sharedInstance"));
      -[DLWLwipRouteManager resetPacket:](v9, "resetPacket:", v4);
    }
    else
    {
      v9 = objc_retainAutoreleasedReturnValue(+[DLWLwipRouteManager sharedInstance](&OBJC_CLASS___DLWLwipRouteManager, "sharedInstance"));
      -[DLWLwipRouteManager resetPacket:serverHash:](
        v9,
        "resetPacket:serverHash:",
        v4,
        -[DLWLowSocket serverHash](self, "serverHash"));
    }
    objc_release(v9);
  }
  objc_release(v4);
}