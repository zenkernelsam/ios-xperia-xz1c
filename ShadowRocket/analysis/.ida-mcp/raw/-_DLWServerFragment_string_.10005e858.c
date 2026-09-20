// -[DLWServerFragment string] @ 0x10005e858
id __cdecl -[DLWServerFragment string](DLWServerFragment *self, SEL a2)
{
  _BOOL8 v3; // x21
  __int64 v4; // x22
  __int64 v5; // x23
  __int64 v6; // x24
  __int64 v7; // x25
  NSString *v8; // x19
  NSString *v9; // x20

  v3 = -[DLWServerFragment enabled](self, "enabled");
  v4 = -[DLWServerFragment lengthMin](self, "lengthMin");
  v5 = -[DLWServerFragment lengthMax](self, "lengthMax");
  v6 = -[DLWServerFragment intervalMin](self, "intervalMin");
  v7 = -[DLWServerFragment intervalMax](self, "intervalMax");
  v8 = objc_retainAutoreleasedReturnValue(-[DLWServerFragment packets](self, "packets"));
  v9 = objc_retainAutoreleasedReturnValue(
         +[NSString stringWithFormat:](
           &OBJC_CLASS___NSString,
           "stringWithFormat:",
           CFSTR("%d,%d-%d,%d-%d,%@"),
           v3,
           v4,
           v5,
           v6,
           v7,
           v8));
  objc_release(v8);
  return objc_autoreleaseReturnValue(v9);
}
