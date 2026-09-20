// -[DLWLwipContext lwipSocketDidClose] @ 0x1001aa908 size=0xa4
void __cdecl -[DLWLwipContext lwipSocketDidClose](DLWLwipContext *self, SEL a2)
{
  _QWORD *v3; // x19
  __int64 v4; // x1
  OS_dispatch_queue *v5; // x20
  _QWORD v6[5]; // [xsp+8h] [xbp-38h] BYREF

  v6[0] = _NSConcreteStackBlock;
  v6[1] = 3254779904LL;
  v6[2] = sub_1001AA9AC;
  v6[3] = &unk_100718448;
  v6[4] = self;
  v3 = objc_retainBlock(v6);
  if ( (unsigned int)sub_1000B8268(v3, v4) )
  {
    ((void (__fastcall *)(_QWORD *))v3[2])(v3);
  }
  else
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWLwipContext queue](self, "queue"));
    dispatch_async((dispatch_queue_t)v5, v3);
    objc_release(v5);
  }
  objc_release(v3);
}