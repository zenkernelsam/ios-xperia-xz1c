// -[DLWMkcpSendingWindow flush:rto:maxInFlightSize:] @ 0x100451f20
void __cdecl -[DLWMkcpSendingWindow flush:rto:maxInFlightSize:](
        DLWMkcpSendingWindow *self,
        SEL a2,
        unsigned int a3,
        unsigned int a4,
        unsigned int a5)
{
  id v9; // x20
  unsigned int v10; // w21
  int v11; // w22
  unsigned int v12; // w21
  _QWORD v13[7]; // [xsp+8h] [xbp-A8h] BYREF
  unsigned int v14; // [xsp+40h] [xbp-70h]
  unsigned int v15; // [xsp+44h] [xbp-6Ch]
  unsigned int v16; // [xsp+48h] [xbp-68h]
  __int64 v17; // [xsp+50h] [xbp-60h] BYREF
  __int64 *v18; // [xsp+58h] [xbp-58h]
  __int64 v19; // [xsp+60h] [xbp-50h]
  int v20; // [xsp+68h] [xbp-48h]
  __int64 v21; // [xsp+70h] [xbp-40h] BYREF
  __int64 *v22; // [xsp+78h] [xbp-38h]
  __int64 v23; // [xsp+80h] [xbp-30h]
  int v24; // [xsp+88h] [xbp-28h]

  if ( !-[DLWMkcpSendingWindow isEmpty](self, "isEmpty") )
  {
    v21 = 0;
    v22 = &v21;
    v23 = 0x2020000000LL;
    v24 = 0;
    v17 = 0;
    v18 = &v17;
    v19 = 0x2020000000LL;
    v20 = 0;
    v13[0] = _NSConcreteStackBlock;
    v13[1] = 3254779904LL;
    v13[2] = sub_100452090;
    v13[3] = &unk_1007327A8;
    v13[4] = self;
    v13[5] = &v21;
    v14 = a3;
    v15 = a4;
    v13[6] = &v17;
    v16 = a5;
    -[DLWMkcpSendingWindow visitWithBlock:](self, "visitWithBlock:", v13);
    v9 = objc_retainAutoreleasedReturnValue(-[DLWMkcpSendingWindow onPacketLoss](self, "onPacketLoss"));
    if ( v9 && *((_DWORD *)v18 + 6) )
    {
      v10 = -[DLWMkcpSendingWindow totalInFlightSize](self, "totalInFlightSize");
      objc_release(v9);
      if ( !v10 )
      {
LABEL_7:
        _Block_object_dispose(&v17, 8);
        _Block_object_dispose(&v21, 8);
        return;
      }
      v11 = *((_DWORD *)v22 + 6);
      v12 = -[DLWMkcpSendingWindow totalInFlightSize](self, "totalInFlightSize");
      v9 = objc_retainAutoreleasedReturnValue(-[DLWMkcpSendingWindow onPacketLoss](self, "onPacketLoss"));
      (*((void (__fastcall **)(id, _QWORD))v9 + 2))(v9, 100 * v11 / v12);
    }
    objc_release(v9);
    goto LABEL_7;
  }
}
