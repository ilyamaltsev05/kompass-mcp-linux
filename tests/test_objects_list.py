import json
from conftest import error_code

def snapshot():
    return {'revision':'rev-1','objects':[
        {'document_id':'doc-1','object_id':'b','type':'circle','geometry':{'center':{'x':1,'y':2},'radius':3},'line_style':'center','details_available':True,'dependencies':[]},
        {'document_id':'doc-1','object_id':'a','type':'unsupported','details_available':False},
    ]}

def test_pagination(call):
    first,_=call('objects_list',{'document_id':'doc-1','limit':1},snapshot(),'list_objects')
    data=first['structuredContent']
    assert data['objects'][0]['object_id']=='a'
    second,_=call('objects_list',{'document_id':'doc-1','limit':1,'cursor':data['next_cursor']},snapshot(),'list_objects')
    assert second['structuredContent']['objects'][0]['geometry']['radius']==3
    assert second['structuredContent']['next_cursor'] is None

def test_filter(call):
    reply,_=call('objects_list',{'document_id':'doc-1','type':'circle'},snapshot(),'list_objects')
    assert len(reply['structuredContent']['objects'])==1
    assert reply['structuredContent']['objects'][0]['line_style']=='center'

def test_empty(call):
    reply,_=call('objects_list',{'document_id':'doc-1'},{'revision':'r','objects':[]},'list_objects')
    assert reply['structuredContent']['objects']==[]

def test_stale_and_foreign_cursor(call):
    for revision,doc,code in [('old','doc-1','STALE_CURSOR'),('rev-1','doc-2','INVALID_ARGUMENT')]:
        cursor=json.dumps({'document':doc,'type':'','revision':revision,'offset':1})
        reply,_=call('objects_list',{'document_id':'doc-1','cursor':cursor},snapshot(),'list_objects')
        assert error_code(reply)==code

def test_limit_before_adapter(call):
    reply,calls=call('objects_list',{'document_id':'doc-1','limit':0})
    assert error_code(reply)=='INVALID_ARGUMENT'
    assert not calls
