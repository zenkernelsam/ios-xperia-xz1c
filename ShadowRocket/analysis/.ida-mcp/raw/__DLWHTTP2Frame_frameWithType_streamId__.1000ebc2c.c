// +[DLWHTTP2Frame frameWithType:streamId:] @ 0x1000ebc2c
// local variable allocation has failed, the output may be wrong!
id __cdecl +[DLWHTTP2Frame frameWithType:streamId:](id a1, SEL a2, unsigned __int8 a3, int a4)
{
  __int64 v4; // x19
  __int64 v5; // x20
  DLWHTTP2Frame *v6; // x21

  v4 = *(_QWORD *)&a4;
  v5 = a3;
  v6 = objc_alloc_init(&OBJC_CLASS___DLWHTTP2Frame);
  -[DLWHTTP2Frame setType:](v6, "setType:", v5);
  -[DLWHTTP2Frame setStreamId:](v6, "setStreamId:", v4);
  return objc_autoreleaseReturnValue(v6);
}
