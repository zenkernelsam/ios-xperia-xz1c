// -[DLWIdentityFile description] @ 0x1001915e8
id __cdecl -[DLWIdentityFile description](DLWIdentityFile *self, SEL a2)
{
  NSString *v3; // x21
  NSString *v4; // x19

  if ( -[DLWIdentityFile pkeyBits](self, "pkeyBits") )
  {
    v3 = objc_retainAutoreleasedReturnValue(-[DLWIdentityFile typeName](self, "typeName"));
    v4 = objc_retainAutoreleasedReturnValue(
           +[NSString stringWithFormat:](
             &OBJC_CLASS___NSString,
             "stringWithFormat:",
             CFSTR("%@ # %d"),
             v3,
             -[DLWIdentityFile pkeyBits](self, "pkeyBits")));
    objc_release(v3);
  }
  else
  {
    v4 = objc_retainAutoreleasedReturnValue(-[DLWIdentityFile typeName](self, "typeName"));
  }
  return objc_autoreleaseReturnValue(v4);
}
