// +[NSUserDefaults sharedUserDefaults] @ 0x10003b358
id __cdecl +[NSUserDefaults sharedUserDefaults](id a1, SEL a2)
{
  if ( qword_100801408 != -1 )
    sub_100520F14(a1, a2);
  return objc_retainAutoreleaseReturnValue((id)qword_100801410);
}
