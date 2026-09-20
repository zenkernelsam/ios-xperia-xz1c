// -[DLWTcpSocket invalidateForFinalRelease] @ 0x10015c8b4
void __cdecl -[DLWTcpSocket invalidateForFinalRelease](DLWTcpSocket *self, SEL a2)
{
  _QWORD v3[6]; // [xsp+0h] [xbp-60h] BYREF
  __int64 v4; // [xsp+30h] [xbp-30h] BYREF
  __int64 *v5; // [xsp+38h] [xbp-28h]
  __int64 v6; // [xsp+40h] [xbp-20h]
  char v7; // [xsp+48h] [xbp-18h]

  v4 = 0;
  v5 = &v4;
  v6 = 0x2020000000LL;
  v7 = 0;
  v3[0] = _NSConcreteStackBlock;
  v3[1] = 3254779904LL;
  v3[2] = sub_10015C964;
  v3[3] = &unk_100718970;
  v3[4] = self;
  v3[5] = &v4;
  -[DLWTcpSocket performBlock:](self, "performBlock:", v3);
  if ( *((_BYTE *)v5 + 24) == 1 )
    -[DLWTcpSocket finishDisconnectForFinalReleaseIfNeeded](self, "finishDisconnectForFinalReleaseIfNeeded");
  _Block_object_dispose(&v4, 8);
}
