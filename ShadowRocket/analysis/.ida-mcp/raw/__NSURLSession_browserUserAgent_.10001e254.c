// +[NSURLSession browserUserAgent] @ 0x10001e254 size=0x30
id __cdecl +[NSURLSession browserUserAgent](id a1, SEL a2)
{
  if ( qword_1008013C8 != -1 )
    sub_100520EEC(a1, a2);
  return objc_retainAutoreleaseReturnValue((id)qword_1008013C0);
}