// -[DLWAnyTLSSession waitingForFIN] @ 0x100048f38 size=0x64
bool __cdecl -[DLWAnyTLSSession waitingForFIN](DLWAnyTLSSession *self, SEL a2)
{
  NSMutableIndexSet *v2; // x20
  bool v3; // w19

  if ( (self->flags & 0x185) != 1 )
    return 0;
  v2 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession streamIds](self, "streamIds"));
  v3 = -[NSMutableIndexSet count](v2, "count") != 0;
  objc_release(v2);
  return v3;
}