// -[DLWGroupTester _needsUpdatePolicyWithWinner:currentKey:] @ 0x10016776c
bool __cdecl -[DLWGroupTester _needsUpdatePolicyWithWinner:currentKey:](DLWGroupTester *self, SEL a2, id a3, id a4)
{
  id v6; // x19
  id v7; // x0
  void *v8; // x20
  NSMutableDictionary *v9; // x23
  void *v10; // x21
  NSMutableDictionary *v11; // x23
  void *v12; // x24
  DLWGroup *v13; // x23
  DLWPolicyGroup *v14; // x24
  bool v15; // w22
  void *v16; // x25
  void *v17; // x26
  void *v18; // x27
  unsigned __int8 v19; // w28
  double v20; // d0
  double v21; // d8
  double v22; // d0
  DLWPolicyGroup *v23; // x0
  int v24; // w22
  double v25; // d0
  double v26; // d8
  double v27; // d0

  v6 = objc_retain(a3);
  v7 = objc_retain(a4);
  v8 = v7;
  if ( v6 )
  {
    if ( objc_msgSend(v7, "length") )
    {
      v9 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester times](self, "times"));
      v10 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v9, "objectForKeyedSubscript:", v8));
      objc_release(v9);
      if ( !v10 )
      {
        v11 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester times](self, "times"));
        v12 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "uppercaseString"));
        v10 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v11, "objectForKeyedSubscript:", v12));
        objc_release(v12);
        objc_release(v11);
        if ( !v10 )
        {
          v15 = 1;
          goto LABEL_20;
        }
      }
      v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "uuid"));
      v14 = objc_retainAutoreleasedReturnValue(objc_msgSend(v10, "uuid"));
      if ( ((unsigned int)-[DLWGroup isEqualToString:](v13, "isEqualToString:", v14) & 1) != 0 )
      {
        v15 = 0;
LABEL_19:
        objc_release(v14);
        objc_release(v13);
        goto LABEL_20;
      }
      v16 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "title"));
      if ( objc_msgSend(v16, "length") )
      {
        v17 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "title"));
        v18 = objc_retainAutoreleasedReturnValue(objc_msgSend(v10, "title"));
        v19 = (unsigned __int8)objc_msgSend(v17, "isEqualToString:", v18);
        objc_release(v18);
        objc_release(v17);
        objc_release(v16);
        objc_release(v14);
        objc_release(v13);
        if ( (v19 & 1) != 0 )
        {
LABEL_16:
          v15 = 0;
LABEL_20:
          objc_release(v10);
          goto LABEL_21;
        }
      }
      else
      {
        objc_release(v16);
        objc_release(v14);
        objc_release(v13);
      }
      objc_msgSend(v6, "score");
      v21 = v20;
      objc_msgSend(v10, "score");
      if ( v21 > v22 )
      {
        v13 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester group](self, "group"));
        v23 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester policyGroup](self, "policyGroup"));
        v14 = v23;
        if ( v13 )
          v23 = (DLWPolicyGroup *)v13;
        v24 = -[DLWPolicyGroup tolerance](v23, "tolerance");
        objc_msgSend(v6, "totalTime");
        v26 = v25;
        objc_msgSend(v10, "totalTime");
        v15 = vabdd_f64(v26, v27) > (double)v24;
        goto LABEL_19;
      }
      goto LABEL_16;
    }
    v15 = 1;
  }
  else
  {
    v15 = 0;
  }
LABEL_21:
  objc_release(v8);
  objc_release(v6);
  return v15;
}
