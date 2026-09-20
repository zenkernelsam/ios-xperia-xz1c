// -[DLWMuxSession total] @ 0x1000bbd38 size=0x6c
unsigned __int64 __cdecl -[DLWMuxSession total](DLWMuxSession *self, SEL a2)
{
  NSMutableIndexSet *v3; // x20
  void *v4; // x21
  NSMutableIndexSet *v5; // x19
  void *v6; // x22

  v3 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession streamIds](self, "streamIds"));
  v4 = -[NSMutableIndexSet count](v3, "count");
  v5 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession queueStreamIds](self, "queueStreamIds"));
  v6 = -[NSMutableIndexSet count](v5, "count");
  objc_release(v5);
  objc_release(v3);
  return (unsigned __int64)v4 + (_QWORD)v6;
}