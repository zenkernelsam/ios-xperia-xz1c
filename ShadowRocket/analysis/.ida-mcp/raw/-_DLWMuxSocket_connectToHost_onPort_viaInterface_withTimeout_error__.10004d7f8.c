// -[DLWMuxSocket connectToHost:onPort:viaInterface:withTimeout:error:] @ 0x10004d7f8
bool __cdecl -[DLWMuxSocket connectToHost:onPort:viaInterface:withTimeout:error:](
        DLWMuxSocket *self,
        SEL a2,
        id a3,
        unsigned __int16 a4,
        unsigned int a5,
        double a6,
        id *a7)
{
  void *v11; // x19
  _QWORD *v12; // x21
  __int64 v13; // x1
  __int64 v14; // x2
  __int64 v15; // x3
  __int64 v16; // x4
  _QWORD v18[4]; // [xsp+0h] [xbp-70h] BYREF
  id v19; // [xsp+20h] [xbp-50h]
  DLWMuxSocket *v20; // [xsp+28h] [xbp-48h]
  double v21; // [xsp+30h] [xbp-40h]
  unsigned int v22; // [xsp+38h] [xbp-38h]
  unsigned __int16 v23; // [xsp+3Ch] [xbp-34h]

  v18[0] = _NSConcreteStackBlock;
  v18[1] = 3254779904LL;
  v18[2] = sub_10004D8D0;
  v18[3] = &unk_1007198A8;
  v11 = objc_retain(objc_msgSend(a3, "copy"));
  v19 = v11;
  v20 = self;
  v22 = a5;
  v23 = a4;
  v21 = a6;
  v12 = objc_retainBlock(v18);
  if ( (unsigned int)sub_10000A884(v12, v13, v14, v15, v16) )
    ((void (__fastcall *)(_QWORD *))v12[2])(v12);
  else
    dispatch_async((dispatch_queue_t)self->socketQueue, v12);
  objc_release(v12);
  objc_release(v19);
  objc_release(v11);
  return 1;
}
