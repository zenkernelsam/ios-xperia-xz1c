// -[FMStatement description] @ 0x10023b360
id __cdecl -[FMStatement description](FMStatement *self, SEL a2)
{
  id v3; // x21
  NSString *v4; // x19
  objc_super v6; // [xsp+20h] [xbp-30h] BYREF

  v6.receiver = self;
  v6.super_class = (Class)&OBJC_CLASS___FMStatement;
  v3 = objc_retainAutoreleasedReturnValue(-[FMStatement description](&v6, "description"));
  v4 = objc_retainAutoreleasedReturnValue(
         +[NSString stringWithFormat:](
           &OBJC_CLASS___NSString,
           "stringWithFormat:",
           CFSTR("%@ %ld hit(s) for query %@"),
           v3,
           self->_useCount,
           self->_query));
  objc_release(v3);
  return objc_autoreleaseReturnValue(v4);
}
