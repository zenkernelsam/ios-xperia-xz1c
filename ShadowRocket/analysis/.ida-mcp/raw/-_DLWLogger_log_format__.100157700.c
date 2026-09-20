// -[DLWLogger log:format:] @ 0x100157700
void __cdecl -[DLWLogger log:format:](DLWLogger *self, SEL a2, unsigned __int64 a3, id a4)
{
  id v5; // x21
  void *v6; // x19
  NSObject *queue; // x20
  _QWORD v8[4]; // [xsp+0h] [xbp-60h] BYREF
  id v9; // [xsp+20h] [xbp-40h]
  id v10; // [xsp+28h] [xbp-38h] BYREF
  id location[2]; // [xsp+30h] [xbp-30h] BYREF
  char v12; // [xsp+70h] [xbp+10h] BYREF

  location[1] = &v12;
  v5 = objc_retain(a4);
  v6 = objc_msgSend(objc_alloc((Class)&OBJC_CLASS___NSString), "initWithFormat:arguments:", v5, &v12);
  objc_release(v5);
  if ( v6 )
  {
    objc_initWeak(location, self);
    queue = (NSObject *)self->_queue;
    v8[0] = _NSConcreteStackBlock;
    v8[1] = 3254779904LL;
    v8[2] = sub_1001577F0;
    v8[3] = &unk_100718F80;
    objc_copyWeak(&v10, location);
    v9 = objc_retain(v6);
    dispatch_async(queue, v8);
    objc_release(v9);
    objc_destroyWeak(&v10);
    objc_destroyWeak(location);
  }
  objc_release(v6);
}
