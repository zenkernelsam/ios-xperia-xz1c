// -[DLWHostRecord parseItems] @ 0x100018edc
void __cdecl -[DLWHostRecord parseItems](DLWHostRecord *self, SEL a2)
{
  unsigned __int8 v3; // w21
  NSCharacterSet *v4; // x20
  NSString *v5; // x23
  id v6; // x22

  v3 = -[DLWHostRecord type](self, "type");
  v4 = objc_retainAutoreleasedReturnValue(
         +[NSCharacterSet characterSetWithCharactersInString:](
           &OBJC_CLASS___NSCharacterSet,
           "characterSetWithCharactersInString:",
           CFSTR(", \t")));
  v5 = objc_retainAutoreleasedReturnValue(-[DLWHostRecord value](self, "value"));
  v6 = objc_retainAutoreleasedReturnValue(-[NSString dlw_componentsSeparatedByCharactersInSet:](v5, "dlw_componentsSeparatedByCharactersInSet:", v4));
  objc_release(v5);
  if ( !-[DLWHostRecord parseCNameItems:flags:](self, "parseCNameItems:flags:", v6, v3 & 0x30) )
    -[DLWHostRecord parseIPItems:flags:](self, "parseIPItems:flags:", v6, v3 & 0x30);
  objc_release(v6);
  objc_release(v4);
}
