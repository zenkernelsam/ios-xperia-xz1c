// -[DLWMuxSocket connectToAddress:viaInterface:withTimeout:error:] @ 0x10004dc40
bool __cdecl -[DLWMuxSocket connectToAddress:viaInterface:withTimeout:error:](
        DLWMuxSocket *self,
        SEL a2,
        id a3,
        unsigned int a4,
        double a5,
        id *a6)
{
  void *v8; // x19
  _QWORD *v9; // x21
  __int64 v10; // x1
  __int64 v11; // x2
  __int64 v12; // x3
  __int64 v13; // x4
  _QWORD v15[5]; // [xsp+0h] [xbp-70h] BYREF
  id v16; // [xsp+28h] [xbp-48h]
  double v17; // [xsp+30h] [xbp-40h]
  unsigned int v18; // [xsp+38h] [xbp-38h]

  v15[0] = _NSConcreteStackBlock;
  v15[1] = 3254779904LL;
  v15[2] = sub_10004DD14;
  v15[3] = &unk_100718AC0;
  v15[4] = self;
  v18 = a4;
  v8 = objc_retain(objc_msgSend(a3, "copy"));
  v16 = v8;
  v17 = a5;
  v9 = objc_retainBlock(v15);
  if ( (unsigned int)sub_10000A884(v9, v10, v11, v12, v13) )
    ((void (__fastcall *)(_QWORD *))v9[2])(v9);
  else
    dispatch_async((dispatch_queue_t)self->socketQueue, v9);
  objc_release(v9);
  objc_release(v16);
  objc_release(v8);
  return 1;
}
