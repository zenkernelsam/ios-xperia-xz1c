// +[NSURLSession defaultUserAgent] @ 0x10001e0e8 size=0x30
id __cdecl +[NSURLSession defaultUserAgent](id a1, SEL a2)
{
  if ( qword_1008013B8 != -1 )
    sub_100520ED8(a1, a2);
  return objc_retainAutoreleaseReturnValue((id)qword_1008013B0);
}