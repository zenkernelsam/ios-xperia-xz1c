// -[DLWHTTP2Session isFull] @ 0x1000fe5f8 size=0x68
bool __cdecl -[DLWHTTP2Session isFull](DLWHTTP2Session *self, SEL a2)
{
  unsigned __int64 v3; // x20
  bool v4; // w19
  NSMutableIndexSet *v5; // x20

  v3 = -[DLWMuxSession reuseTimes](self, "reuseTimes");
  if ( v3 > -[DLWMuxSession maxReuseTimes](self, "maxReuseTimes") )
    return 1;
  v5 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession streamIds](self, "streamIds"));
  v4 = (unsigned __int64)-[NSMutableIndexSet count](v5, "count") > 7;
  objc_release(v5);
  return v4;
}