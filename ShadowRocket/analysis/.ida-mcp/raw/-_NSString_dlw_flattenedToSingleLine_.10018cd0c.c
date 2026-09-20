// -[NSString dlw_flattenedToSingleLine] @ 0x10018cd0c
id __cdecl -[NSString dlw_flattenedToSingleLine](NSString *self, SEL a2)
{
  void *v3; // x19
  void *v4; // x20

  if ( qword_1008017C0 != -1 )
    sub_100521A98(self, a2);
  v3 = objc_retainAutoreleasedReturnValue(
         objc_msgSend(
           (id)qword_1008017B8,
           "stringByReplacingMatchesInString:options:range:withTemplate:",
           self,
           0,
           0,
           -[NSString length](self, "length"),
           &stru_100735290));
  v4 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "stringByReplacingOccurrencesOfString:withString:", CFSTR("，"), CFSTR(",")));
  objc_release(v3);
  return objc_autoreleaseReturnValue(v4);
}
