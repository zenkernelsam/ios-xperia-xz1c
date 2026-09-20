// +[NSURLComponents dlw_componentsWithString:] @ 0x1001257a8
id __cdecl +[NSURLComponents dlw_componentsWithString:](id a1, SEL a2, id a3)
{
  void *v4; // x20
  void *v5; // x19

  v4 = objc_retainAutoreleasedReturnValue(objc_msgSend(a3, "escapedURLString"));
  v5 = objc_retainAutoreleasedReturnValue(objc_msgSend(a1, "componentsWithString:", v4));
  objc_release(v4);
  return objc_autoreleaseReturnValue(v5);
}
