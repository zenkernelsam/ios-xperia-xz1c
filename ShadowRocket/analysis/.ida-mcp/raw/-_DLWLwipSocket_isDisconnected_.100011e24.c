// -[DLWLwipSocket isDisconnected] @ 0x100011e24
bool __cdecl -[DLWLwipSocket isDisconnected](DLWLwipSocket *self, SEL a2)
{
  char v2; // w19
  _QWORD v4[6]; // [xsp+0h] [xbp-60h] BYREF
  __int64 v5; // [xsp+30h] [xbp-30h] BYREF
  __int64 *v6; // [xsp+38h] [xbp-28h]
  __int64 v7; // [xsp+40h] [xbp-20h]
  char v8; // [xsp+48h] [xbp-18h]

  v5 = 0;
  v6 = &v5;
  v7 = 0x2020000000LL;
  v8 = 1;
  v4[0] = _NSConcreteStackBlock;
  v4[1] = 3254779904LL;
  v4[2] = sub_100011EC8;
  v4[3] = &unk_100718970;
  v4[4] = self;
  v4[5] = &v5;
  -[DLWLwipSocket performBlock:](self, "performBlock:", v4);
  v2 = *((_BYTE *)v6 + 24);
  _Block_object_dispose(&v5, 8);
  return v2;
}
