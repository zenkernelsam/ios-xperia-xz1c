// -[FMDatabase setApplicationID:] @ 0x10023c3a8
// local variable allocation has failed, the output may be wrong!
void __cdecl -[FMDatabase setApplicationID:](FMDatabase *self, SEL a2, unsigned int a3)
{
  NSString *v4; // x20
  id v5; // x19

  v4 = objc_retainAutoreleasedReturnValue(
         +[NSString stringWithFormat:](
           &OBJC_CLASS___NSString,
           "stringWithFormat:",
           CFSTR("pragma application_id=%d"),
           *(_QWORD *)&a3));
  v5 = objc_retainAutoreleasedReturnValue(-[FMDatabase executeQuery:](self, "executeQuery:", v4));
  objc_msgSend(v5, "next");
  objc_msgSend(v5, "close");
  objc_release(v5);
  objc_release(v4);
}
