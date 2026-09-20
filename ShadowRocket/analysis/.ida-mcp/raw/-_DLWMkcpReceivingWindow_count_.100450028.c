// -[DLWMkcpReceivingWindow count] @ 0x100450028
unsigned __int64 __cdecl -[DLWMkcpReceivingWindow count](DLWMkcpReceivingWindow *self, SEL a2)
{
  NSMutableDictionary *v2; // x19
  void *v3; // x20

  v2 = objc_retainAutoreleasedReturnValue(-[DLWMkcpReceivingWindow cache](self, "cache"));
  v3 = -[NSMutableDictionary count](v2, "count");
  objc_release(v2);
  return (unsigned __int64)v3;
}
