// -[DLWURLProtocol receiveResponse] @ 0x1000ca140
void __cdecl -[DLWURLProtocol receiveResponse](DLWURLProtocol *self, SEL a2)
{
  OS_nw_connection *v3; // x19
  _QWORD v4[4]; // [xsp+0h] [xbp-40h] BYREF
  id v5; // [xsp+20h] [xbp-20h] BYREF
  id location; // [xsp+28h] [xbp-18h] BYREF

  objc_initWeak(&location, self);
  v3 = objc_retainAutoreleasedReturnValue(-[DLWURLProtocol connection](self, "connection"));
  v4[0] = _NSConcreteStackBlock;
  v4[1] = 3254779904LL;
  v4[2] = sub_1000CA210;
  v4[3] = &unk_10071ADF0;
  objc_copyWeak(&v5, &location);
  nw_connection_receive((nw_connection_t)v3, 1u, 0xFFFFFFFF, v4);
  objc_release(v3);
  objc_destroyWeak(&v5);
  objc_destroyWeak(&location);
}
