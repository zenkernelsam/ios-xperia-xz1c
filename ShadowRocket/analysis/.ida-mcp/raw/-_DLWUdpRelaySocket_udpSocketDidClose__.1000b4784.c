// -[DLWUdpRelaySocket udpSocketDidClose:] @ 0x1000b4784
void __cdecl -[DLWUdpRelaySocket udpSocketDidClose:](DLWUdpRelaySocket *self, SEL a2, id a3)
{
  DLWUdpSocket *v4; // x20
  DLWUdpSocket *v5; // x20
  OS_dispatch_queue *v6; // x19
  DLWUdpSocket *v7; // x20
  _QWORD block[4]; // [xsp+8h] [xbp-38h] BYREF
  id v9; // [xsp+28h] [xbp-18h]

  -[DLWRelaySocket notifyDelegateDidClose](self, "notifyDelegateDidClose", a3);
  v4 = objc_retainAutoreleasedReturnValue(-[DLWUdpRelaySocket socket](self, "socket"));
  objc_release(v4);
  if ( v4 )
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWUdpRelaySocket socket](self, "socket"));
    -[DLWUdpSocket synchronouslySetDelegate:](v5, "synchronouslySetDelegate:", 0);
    -[DLWUdpRelaySocket setSocket:](self, "setSocket:", 0);
    v6 = objc_retainAutoreleasedReturnValue(-[DLWRelaySocket queue](self, "queue"));
    block[0] = _NSConcreteStackBlock;
    block[1] = 3254779904LL;
    block[2] = sub_1000B4864;
    block[3] = &unk_100718448;
    v9 = v5;
    v7 = objc_retain(v5);
    dispatch_async((dispatch_queue_t)v6, block);
    objc_release(v6);
    objc_release(v9);
    objc_release(v7);
  }
}
