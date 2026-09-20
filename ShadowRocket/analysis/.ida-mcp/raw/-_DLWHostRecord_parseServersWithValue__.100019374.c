// -[DLWHostRecord parseServersWithValue:] @ 0x100019374
id __cdecl -[DLWHostRecord parseServersWithValue:](DLWHostRecord *self, SEL a2, id a3)
{
  id v3; // x20
  NSCharacterSet *v4; // x19
  void *v5; // x21
  NSOrderedSet *v6; // x20
  NSArray *v7; // x22

  v3 = objc_retain(a3);
  v4 = objc_retainAutoreleasedReturnValue(
         +[NSCharacterSet characterSetWithCharactersInString:](
           &OBJC_CLASS___NSCharacterSet,
           "characterSetWithCharactersInString:",
           CFSTR(", \t")));
  v5 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "dlw_componentsSeparatedByCharactersInSet:", v4));
  objc_release(v3);
  v6 = objc_retainAutoreleasedReturnValue(+[NSOrderedSet orderedSetWithArray:](&OBJC_CLASS___NSOrderedSet, "orderedSetWithArray:", v5));
  v7 = objc_retainAutoreleasedReturnValue(-[NSOrderedSet array](v6, "array"));
  objc_release(v6);
  objc_release(v5);
  objc_release(v4);
  return objc_autoreleaseReturnValue(v7);
}
