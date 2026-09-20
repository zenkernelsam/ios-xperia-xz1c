// -[DLWSnellSession waitingForFIN] @ 0x10004bad0 size=0x58
bool __cdecl -[DLWSnellSession waitingForFIN](DLWSnellSession *self, SEL a2)
{
  bool v2; // w19
  NSMutableIndexSet *v3; // x20

  if ( (self->flags & 1) == 0 )
    return 0;
  v3 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession streamIds](self, "streamIds"));
  v2 = -[NSMutableIndexSet count](v3, "count") != 0;
  objc_release(v3);
  return v2;
}