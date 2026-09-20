// -[DLWLogger truncate] @ 0x1001573ec
void __cdecl -[DLWLogger truncate](DLWLogger *self, SEL a2)
{
  NSObject *queue; // x8
  _QWORD block[5]; // [xsp+8h] [xbp-28h] BYREF

  queue = (NSObject *)self->_queue;
  block[0] = _NSConcreteStackBlock;
  block[1] = 3254779904LL;
  block[2] = sub_100157444;
  block[3] = &unk_100718448;
  block[4] = self;
  dispatch_async(queue, block);
}
