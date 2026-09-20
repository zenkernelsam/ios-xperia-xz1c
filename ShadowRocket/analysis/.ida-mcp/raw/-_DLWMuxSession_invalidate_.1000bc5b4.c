// -[DLWMuxSession invalidate] @ 0x1000bc5b4 size=0x9c
void __cdecl -[DLWMuxSession invalidate](DLWMuxSession *self, SEL a2)
{
  OS_dispatch_queue *v3; // x20
  _QWORD block[5]; // [xsp+8h] [xbp-38h] BYREF

  if ( -[DLWMuxSession prepareInvalidate](self, "prepareInvalidate") )
  {
    if ( (unsigned int)sub_10000A884() )
    {
      -[DLWMuxSession performInvalidate](self, "performInvalidate");
    }
    else
    {
      v3 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession queue](self, "queue"));
      block[0] = _NSConcreteStackBlock;
      block[1] = 3254779904LL;
      block[2] = sub_1000BC650;
      block[3] = &unk_100718448;
      block[4] = self;
      dispatch_async((dispatch_queue_t)v3, block);
      objc_release(v3);
    }
  }
}