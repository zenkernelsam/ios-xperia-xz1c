// -[DLWLwipContext activeSocketCount] @ 0x1001aa224 size=0xc4
unsigned __int64 __cdecl -[DLWLwipContext activeSocketCount](DLWLwipContext *self, SEL a2)
{
  unsigned __int64 activeSocketCount; // x19
  OS_dispatch_queue *v4; // x20
  _QWORD v6[6]; // [xsp+0h] [xbp-60h] BYREF
  __int64 v7; // [xsp+30h] [xbp-30h] BYREF
  __int64 *v8; // [xsp+38h] [xbp-28h]
  __int64 v9; // [xsp+40h] [xbp-20h]
  __int64 v10; // [xsp+48h] [xbp-18h]

  v7 = 0;
  v8 = &v7;
  v9 = 0x2020000000LL;
  v10 = 0;
  if ( (unsigned int)sub_1000B8268(self, a2) )
  {
    activeSocketCount = self->_activeSocketCount;
    v8[3] = activeSocketCount;
  }
  else
  {
    v4 = objc_retainAutoreleasedReturnValue(-[DLWLwipContext queue](self, "queue"));
    v6[0] = _NSConcreteStackBlock;
    v6[1] = 3254779904LL;
    v6[2] = sub_1001AA300;
    v6[3] = &unk_100718970;
    v6[4] = self;
    v6[5] = &v7;
    dispatch_sync((dispatch_queue_t)v4, v6);
    objc_release(v4);
    activeSocketCount = v8[3];
  }
  _Block_object_dispose(&v7, 8);
  return activeSocketCount;
}