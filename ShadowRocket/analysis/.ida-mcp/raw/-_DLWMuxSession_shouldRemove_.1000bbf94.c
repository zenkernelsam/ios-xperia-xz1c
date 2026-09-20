// -[DLWMuxSession shouldRemove] @ 0x1000bbf94 size=0x88
bool __cdecl -[DLWMuxSession shouldRemove](DLWMuxSession *self, SEL a2)
{
  bool v3; // w19
  unsigned __int64 v4; // x20
  NSMutableIndexSet *v5; // x20

  if ( -[DLWMuxSession isSessionTimeout](self, "isSessionTimeout") )
    return 1;
  if ( !-[DLWMuxSession maxReuseTimes](self, "maxReuseTimes") )
    return 0;
  v4 = -[DLWMuxSession reuseTimes](self, "reuseTimes");
  if ( v4 <= -[DLWMuxSession maxReuseTimes](self, "maxReuseTimes") )
    return 0;
  v5 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession streamIds](self, "streamIds"));
  v3 = -[NSMutableIndexSet count](v5, "count") == 0;
  objc_release(v5);
  return v3;
}