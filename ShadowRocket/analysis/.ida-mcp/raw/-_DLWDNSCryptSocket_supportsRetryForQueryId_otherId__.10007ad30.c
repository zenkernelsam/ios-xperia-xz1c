// -[DLWDNSCryptSocket supportsRetryForQueryId:otherId:] @ 0x10007ad30 size=0x90
bool __cdecl -[DLWDNSCryptSocket supportsRetryForQueryId:otherId:](
        DLWDNSCryptSocket *self,
        SEL a2,
        unsigned __int16 a3,
        unsigned __int16 a4)
{
  char v4; // w19
  _QWORD v6[6]; // [xsp+8h] [xbp-68h] BYREF
  unsigned __int16 v7; // [xsp+38h] [xbp-38h]
  unsigned __int16 v8; // [xsp+3Ah] [xbp-36h]
  __int64 v9; // [xsp+40h] [xbp-30h] BYREF
  __int64 *v10; // [xsp+48h] [xbp-28h]
  __int64 v11; // [xsp+50h] [xbp-20h]
  char v12; // [xsp+58h] [xbp-18h]

  v9 = 0;
  v10 = &v9;
  v11 = 0x2020000000LL;
  v12 = 0;
  v6[0] = _NSConcreteStackBlock;
  v6[1] = 3254779904LL;
  v6[2] = sub_10007ADD8;
  v6[3] = &unk_100719F98;
  v7 = a3;
  v8 = a4;
  v6[4] = self;
  v6[5] = &v9;
  -[DLWDNSBaseSocket performBlock:](self, "performBlock:", v6);
  v4 = *((_BYTE *)v10 + 24);
  _Block_object_dispose(&v9, 8);
  return v4;
}