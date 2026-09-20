// -[DLWDohSocket connectWithServer:] @ 0x1001a8fe4 size=0xbc
void __cdecl -[DLWDohSocket connectWithServer:](DLWDohSocket *self, SEL a2, id a3)
{
  id v4; // x20
  OS_dispatch_queue *v5; // x21
  _QWORD v6[5]; // [xsp+0h] [xbp-50h] BYREF
  int v7; // [xsp+28h] [xbp-28h]

  v4 = objc_retain(a3);
  -[DLWDNSBaseSocket setPending:](self, "setPending:", 1);
  -[DLWDNSBaseSocket setDnsServer:](self, "setDnsServer:", v4);
  objc_release(v4);
  LODWORD(v4) = -[DLWDNSBaseSocket sentinel](self, "sentinel");
  v5 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket queue](self, "queue"));
  v6[0] = _NSConcreteStackBlock;
  v6[1] = 3254779904LL;
  v6[2] = sub_1001A90A0;
  v6[3] = &unk_100719848;
  v7 = (int)v4;
  v6[4] = self;
  dispatch_async((dispatch_queue_t)v5, v6);
  objc_release(v5);
}