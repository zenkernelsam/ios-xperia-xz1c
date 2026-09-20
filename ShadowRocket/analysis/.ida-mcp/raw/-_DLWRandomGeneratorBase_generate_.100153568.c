// -[DLWRandomGeneratorBase generate] @ 0x100153568
id __cdecl -[DLWRandomGeneratorBase generate](DLWRandomGeneratorBase *self, SEL a2)
{
  NSMutableData *v2; // x19

  v2 = objc_retainAutoreleasedReturnValue(
         +[NSMutableData dataWithLength:](
           &OBJC_CLASS___NSMutableData,
           "dataWithLength:",
           -[DLWRandomGeneratorBase size](self, "size")));
  arc4random_buf(
    -[NSMutableData mutableBytes](objc_retainAutorelease(v2), "mutableBytes"),
    -[NSMutableData length](v2, "length"));
  return objc_autoreleaseReturnValue(v2);
}
