// +[NSMutableData dataWithPbuf:] @ 0x1000b80b4
NSMutableData *__cdecl +[NSMutableData dataWithPbuf:](id a1, SEL a2, pbuf *a3)
{
  NSMutableData *v4; // x0
  NSMutableData *v5; // x19
  NSMutableData *v6; // x0

  v4 = objc_retainAutoreleasedReturnValue(+[NSMutableData dataWithLength:](&OBJC_CLASS___NSMutableData, "dataWithLength:", a3->var2));
  v5 = v4;
  if ( v4 )
  {
    pbuf_copy_partial(a3, -[NSMutableData mutableBytes](objc_retainAutorelease(v4), "mutableBytes"), a3->var2, 0);
    v6 = objc_retain(v5);
  }
  objc_release(v5);
  return objc_autoreleaseReturnValue(v5);
}
