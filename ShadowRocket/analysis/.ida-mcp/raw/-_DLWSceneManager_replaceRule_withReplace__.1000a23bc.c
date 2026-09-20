// -[DLWSceneManager replaceRule:withReplace:] @ 0x1000a23bc
void __cdecl -[DLWSceneManager replaceRule:withReplace:](DLWSceneManager *self, SEL a2, id a3, id a4)
{
  id v6; // x19
  id v7; // x21
  NSMutableArray *v8; // x22
  void *v9; // x23
  __int64 v10; // x27
  unsigned __int64 v11; // x22
  void *v12; // x23
  NSMutableArray *v13; // x25
  void *v14; // x24
  void *v15; // x25
  unsigned int v16; // w26
  NSMutableArray *v17; // x23
  void *v18; // x24

  v6 = objc_retain(a3);
  v7 = objc_retain(a4);
  v8 = objc_retainAutoreleasedReturnValue(-[DLWSceneManager scenes](self, "scenes"));
  v9 = -[NSMutableArray count](v8, "count");
  objc_release(v8);
  if ( v9 )
  {
    v10 = 0;
    v11 = 0;
    do
    {
      v12 = objc_autoreleasePoolPush();
      v13 = objc_retainAutoreleasedReturnValue(-[DLWSceneManager scenes](self, "scenes"));
      v14 = objc_retainAutoreleasedReturnValue(-[NSMutableArray objectAtIndexedSubscript:](v13, "objectAtIndexedSubscript:", v11));
      objc_release(v13);
      if ( objc_msgSend(v6, "length") )
      {
        v15 = objc_retainAutoreleasedReturnValue(objc_msgSend(v14, "rule"));
        v16 = (unsigned int)objc_msgSend(v15, "isEqualToString:", v6);
        objc_release(v15);
        if ( v16 )
        {
          objc_msgSend(v14, "setRule:", v7);
          ++v10;
        }
      }
      objc_release(v14);
      objc_autoreleasePoolPop(v12);
      ++v11;
      v17 = objc_retainAutoreleasedReturnValue(-[DLWSceneManager scenes](self, "scenes"));
      v18 = -[NSMutableArray count](v17, "count");
      objc_release(v17);
    }
    while ( v11 < (unsigned __int64)v18 );
    if ( v10 )
      -[DLWSceneManager synchronize](self, "synchronize");
  }
  objc_release(v7);
  objc_release(v6);
}
