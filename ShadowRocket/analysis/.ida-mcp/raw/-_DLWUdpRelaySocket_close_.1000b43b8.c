// -[DLWUdpRelaySocket close] @ 0x1000b43b8
void __cdecl -[DLWUdpRelaySocket close](DLWUdpRelaySocket *self, SEL a2)
{
  DLWUdpSocket *v3; // x20
  DLWUdpSocket *v4; // x20
  OS_dispatch_queue *v5; // x19
  DLWUdpSocket *v6; // x20
  _QWORD block[4]; // [xsp+8h] [xbp-38h] BYREF
  id v8; // [xsp+28h] [xbp-18h]

  -[DLWRelaySocket setClosed:](self, "setClosed:", 1);
  -[DLWRelaySocket setDelegate:](self, "setDelegate:", 0);
  v3 = objc_retainAutoreleasedReturnValue(-[DLWUdpRelaySocket socket](self, "socket"));
  objc_release(v3);
  if ( v3 )
  {
    v4 = objc_retainAutoreleasedReturnValue(-[DLWUdpRelaySocket socket](self, "socket"));
    -[DLWUdpSocket setDelegate:](v4, "setDelegate:", 0);
    -[DLWUdpSocket disconnect](v4, "disconnect");
    -[DLWUdpRelaySocket setSocket:](self, "setSocket:", 0);
    v5 = objc_retainAutoreleasedReturnValue(-[DLWRelaySocket queue](self, "queue"));
    block[0] = _NSConcreteStackBlock;
    block[1] = 3254779904LL;
    block[2] = sub_1000B44B0;
    block[3] = &unk_100718448;
    v8 = v4;
    v6 = objc_retain(v4);
    dispatch_async((dispatch_queue_t)v5, block);
    objc_release(v5);
    objc_release(v8);
    objc_release(v6);
  }
}
