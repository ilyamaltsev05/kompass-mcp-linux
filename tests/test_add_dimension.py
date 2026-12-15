import math
import pytest
from conftest import error_code

BASE={'document_id':'doc-1','placement':{'x':10,'y':20}}
CIRCLE={'document_id':'doc-1','object_id':'c1','type':'circle','geometry':{'center':{'x':0,'y':0},'radius':5}}

def dimension(kind,value,refs):
    return {'document_id':'doc-1','objects':[{'object_id':'dim1','type':'dimension','geometry':{'kind':kind,'value':value,'references':refs,'placement':BASE['placement']}}]}

@pytest.mark.parametrize('args,value,refs', [
    ({'kind':'linear','p1':{'x':0,'y':0},'p2':{'x':3,'y':4},'direction':'parallel'},5,[]),
    ({'kind':'linear','p1':{'x':0,'y':0},'p2':{'x':3,'y':4},'direction':'horizontal'},3,[]),
    ({'kind':'linear','p1':{'x':0,'y':0},'p2':{'x':3,'y':4},'direction':'vertical'},4,[]),
    ({'kind':'diameter','object_id':'c1'},10,['c1']),
    ({'kind':'radial','object_id':'c1'},5,['c1']),
    ({'kind':'angular','vertex':{'x':0,'y':0},'first':{'x':10,'y':0},'second':{'x':10,'y':10}},45,[]),
])
def test_dimension_kinds(call,args,value,refs):
    reply,calls=call('add_dimension',{**BASE,**args},dimension(args['kind'],value,refs),setup={'objects':{'c1':CIRCLE}})
    assert reply['structuredContent']['objects'][0]['type']=='dimension'
    assert math.isclose(calls[-1]['arguments']['nominal_value'],value,abs_tol=1e-6)

def test_linear_object_support(call):
    line={'document_id':'doc-1','object_id':'l1','type':'line','geometry':{'start':{'x':0,'y':0},'end':{'x':100,'y':0}}}
    reply,_=call('add_dimension',{**BASE,'kind':'linear','object_id':'l1','direction':'horizontal'},dimension('linear',100,['l1']),setup={'objects':{'l1':line}})
    assert reply['structuredContent']['objects'][0]['geometry']['value']==100

def test_wrong_document_support(call):
    item={**CIRCLE,'document_id':'doc-2'}
    reply,calls=call('add_dimension',{**BASE,'kind':'radial','object_id':'c1'},setup={'objects':{'c1':item}})
    assert error_code(reply)=='OBJECT_NOT_FOUND'
    assert not calls

def test_wrong_support_type(call):
    item={**CIRCLE,'type':'text'}
    reply,calls=call('add_dimension',{**BASE,'kind':'diameter','object_id':'c1'},setup={'objects':{'c1':item}})
    assert error_code(reply)=='INVALID_ARGUMENT'
    assert not calls

def test_zero_linear_dimension(call):
    reply,calls=call('add_dimension',{**BASE,'kind':'linear','p1':{'x':0,'y':0},'p2':{'x':0,'y':10},'direction':'horizontal'})
    assert error_code(reply)=='INVALID_ARGUMENT'
    assert not calls

def test_measured_value_mismatch(call):
    reply,_=call('add_dimension',{**BASE,'kind':'radial','object_id':'c1'},dimension('radial',10,['c1']),setup={'objects':{'c1':CIRCLE}})
    assert error_code(reply)=='ADAPTER_ERROR'
