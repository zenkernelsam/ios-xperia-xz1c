// -[DLWLowSocket resetLocalPacket6:] @ 0x1000268e0 size=0xec
void __cdecl -[DLWLowSocket resetLocalPacket6:](DLWLowSocket *self, SEL a2, id a3)
{
  void *v4; // x19
  char *v5; // x0
  _BOOL4 v7; // w8
  DLWServer *v8; // x21
  DLWLwipRouteManager *v9; // x21

  v4 = objc_msgSend(a3, "mutableCopy");
  v5 = (char *)objc_msgSend(objc_retainAutorelease(v4), "mutableBytes");
  v7 = *((_QWORD *)v5 + 1) != *(_QWORD *)self->local_ip6.addr
    || *((_QWORD *)v5 + 2) != *(_QWORD *)&self->local_ip6.addr[2];
  *(_OWORD *)(v5 + 8) = *(_OWORD *)(v5 + 24);
  *(ip6_addr_packed *)(v5 + 24) = self->local_ip6;
  if ( v5[6] == 6 )
  {
    if ( v7 && (v8 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket server](self, "server")), objc_release(v8), v8) )
    {
      v9 = objc_retainAutoreleasedReturnValue(+[DLWLwipRouteManager sharedInstance](&OBJC_CLASS___DLWLwipRouteManager, "sharedInstance"));
      -[DLWLwipRouteManager resetPacket:serverHash:](
        v9,
        "resetPacket:serverHash:",
        v4,
        -[DLWLowSocket serverHash](self, "serverHash"));
    }
    else
    {
      v9 = objc_retainAutoreleasedReturnValue(+[DLWLwipRouteManager sharedInstance](&OBJC_CLASS___DLWLwipRouteManager, "sharedInstance"));
      -[DLWLwipRouteManager resetPacket:](v9, "resetPacket:", v4);
    }
    objc_release(v9);
  }
  objc_release(v4);
}