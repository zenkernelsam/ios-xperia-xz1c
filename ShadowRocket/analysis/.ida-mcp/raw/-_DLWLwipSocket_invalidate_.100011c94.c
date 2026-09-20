// -[DLWLwipSocket invalidate] @ 0x100011c94
void __cdecl -[DLWLwipSocket invalidate](DLWLwipSocket *self, SEL a2)
{
  _QWORD *v3; // x20
  __int64 v4; // x1
  _QWORD v5[5]; // [xsp+8h] [xbp-38h] BYREF

  v5[0] = _NSConcreteStackBlock;
  v5[1] = 3254779904LL;
  v5[2] = sub_100011D20;
  v5[3] = &unk_100718448;
  v5[4] = self;
  v3 = objc_retainBlock(v5);
  if ( (unsigned int)sub_1000B8268(v3, v4) )
    ((void (__fastcall *)(_QWORD *))v3[2])(v3);
  else
    dispatch_sync((dispatch_queue_t)self->socketQueue, v3);
  objc_release(v3);
}
