// -[NSNumber bytesToAvaiUnit] @ 0x100125ad0
id __cdecl -[NSNumber bytesToAvaiUnit](NSNumber *self, SEL a2)
{
  return +[NSString bytesToAvaiUnit:](
           &OBJC_CLASS___NSString,
           "bytesToAvaiUnit:",
           -[NSNumber longLongValue](self, "longLongValue"));
}
