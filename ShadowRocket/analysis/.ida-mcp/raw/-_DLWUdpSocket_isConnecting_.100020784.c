// -[DLWUdpSocket isConnecting] @ 0x100020784
bool __cdecl -[DLWUdpSocket isConnecting](DLWUdpSocket *self, SEL a2)
{
  DLWUdpSocket *v2; // x19
  NSObject *v3; // x20
  _QWORD v5[6]; // [xsp+0h] [xbp-70h] BYREF
  __int64 v6; // [xsp+30h] [xbp-40h] BYREF
  __int64 *v7; // [xsp+38h] [xbp-38h]
  __int64 v8; // [xsp+40h] [xbp-30h]
  char v9; // [xsp+48h] [xbp-28h]

  v2 = self;
  if ( dispatch_get_specific(self->IsOnSocketQueueOrTargetQueueKey) )
  {
    LODWORD(v2) = (LOBYTE(v2->flags) >> 5) & 1;
  }
  else
  {
    v6 = 0;
    v7 = &v6;
    v8 = 0x2020000000LL;
    v9 = 0;
    v3 = objc_retainAutoreleasedReturnValue(-[DLWUdpSocket queue](v2, "queue"));
    v5[0] = _NSConcreteStackBlock;
    v5[1] = 3254779904LL;
    v5[2] = sub_100020864;
    v5[3] = &unk_100718970;
    v5[4] = v2;
    v5[5] = &v6;
    dispatch_sync(v3, v5);
    objc_release(v3);
    LOBYTE(v2) = *((_BYTE *)v7 + 24);
    _Block_object_dispose(&v6, 8);
  }
  return (unsigned __int8)v2 & 1;
}
