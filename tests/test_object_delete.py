import json
import pytest
from conftest import error_code

def test_delete(call):
    item={'document_id':'doc-1','object_id':'o1','dependents':[]}
    reply,calls=call('object_delete',{'document_id':'doc-1','object_id':'o1'},
        {'document_id':'doc-1','deleted_object_id':'o1'},'delete_object',{'objects':{'o1':item}})
    assert reply['structuredContent']['deleted_object_id']=='o1'
    assert calls[-1]['method']=='delete_object'

@pytest.mark.parametrize('objects,code', [({},'OBJECT_NOT_FOUND'),({'o1':{'document_id':'doc-2','object_id':'o1','dependents':[]}},'OBJECT_NOT_FOUND'),({'o1':{'document_id':'doc-1','object_id':'o1','dependents':['dim-1']}},'DEPENDENCY_EXISTS')])
def test_protected_delete(call,objects,code):
    reply,calls=call('object_delete',{'document_id':'doc-1','object_id':'o1'},setup={'objects':objects})
    assert error_code(reply)==code
    assert not calls
    if code=='DEPENDENCY_EXISTS': assert json.loads(reply['content'][0]['text'])['details']['dependent_ids']==['dim-1']
