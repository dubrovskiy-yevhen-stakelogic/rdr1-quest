#include "stereo/CharacterReceiver.h"
#include <cassert>
#include <cstdio>
#include <utility>
using namespace rdrvr::engine::characterreceiver;
int main(){
    VkPipelineShaderStageCreateInfo stages[2]{};
    stages[0].stage=VK_SHADER_STAGE_VERTEX_BIT;
    stages[1].stage=VK_SHADER_STAGE_FRAGMENT_BIT;
    stages[0].pName="VSCharacterShadowBlendSkinnedPacked";
    stages[1].pName="PSCharacterShadowBlendAlphaRDR2";
    VkPipelineRasterizationStateCreateInfo raster{};
    VkPipelineColorBlendAttachmentState a{};
    a.blendEnable=1;a.colorWriteMask=8;a.dstAlphaBlendFactor=VK_BLEND_FACTOR_SRC_COLOR;
    VkPipelineColorBlendStateCreateInfo blend{};
    blend.attachmentCount=1;blend.pAttachments=&a;
    VkGraphicsPipelineCreateInfo p{};
    p.pRasterizationState=&raster;p.pColorBlendState=&blend;p.stageCount=2;p.pStages=stages;
    assert(matches(p));
    stages[1].pName="PSCharacterShadowBlendRDR2";
    std::swap(stages[0],stages[1]);
    VkGraphicsPipelineCreateInfo group[]{p,p,p};
    group[1].stageCount=1;
    Batch b;
    auto result=b.prepare(group,3);
    assert(result!=group&&a.colorWriteMask==8);
    for(int i:{0,2})assert(result[i].pColorBlendState->pAttachments[0].colorWriteMask==0);
    assert(result[1].pColorBlendState==&blend);
    a.colorWriteMask=15;assert(!matches(p));a.colorWriteMask=8;
    a.blendEnable=0;assert(!matches(p));a.blendEnable=1;
    stages[0].pName="PS_DirectionalShadow";assert(!matches(p));
    stages[0].pName="PSCharacterShadowBlendRDR2";stages[1].pName="VSShadowDepthSkinnedPacked";
    assert(!matches(p)&&Batch{}.prepare(group,3)==group);
    VkPipelineDepthStencilStateCreateInfo depth{};
    depth.depthTestEnable=depth.depthWriteEnable=1;
    depth.depthCompareOp=VK_COMPARE_OP_LESS_OR_EQUAL;
    VkGraphicsPipelineCreateInfo sun=p;
    sun.pDepthStencilState=&depth;sun.pColorBlendState=nullptr;
    raster.depthBiasEnable=1;raster.depthBiasConstantFactor=32;raster.depthBiasSlopeFactor=2;
    Batch sunBatch;
    auto changed=sunBatch.prepare(&sun,1);
    assert(changed!=&sun&&changed->pRasterizationState->depthBiasConstantFactor==2080);
    assert(changed->pRasterizationState->depthBiasSlopeFactor==2&&raster.depthBiasConstantFactor==32);
    assert(Batch{}.prepare(&sun,1,0)==&sun);
    stages[1].pName="VSPointLightShadowSkinnedPacked";assert(!caster(sun));
    stages[1].pName="VSShadowDepthPacked";assert(!caster(sun));
    stages[1].pName="VSShadowDepthAlphaSkinnedPacked";assert(caster(sun));
    VkDynamicState dynamic=VK_DYNAMIC_STATE_DEPTH_BIAS;
    VkPipelineDynamicStateCreateInfo ds{};
    ds.dynamicStateCount=1;ds.pDynamicStates=&dynamic;sun.pDynamicState=&ds;
    assert(!caster(sun));
    // Optional stdin rows from a pipeline capture.
    char line[1024],vs[256],fs[256];unsigned rows=0,hits=0;
    while(std::fgets(line,sizeof line,stdin)){
        unsigned mask,en,src,dst,op;
        if(std::sscanf(line,"%255s %255s %*s %*s %*s color%x.%u.%u.%u.%u",vs,fs,&mask,&en,&src,&dst,&op)!=7)continue;
        stages[1].pName=vs;stages[0].pName=fs;
        a.colorWriteMask=mask;a.blendEnable=en;a.srcAlphaBlendFactor=VkBlendFactor(src);
        a.dstAlphaBlendFactor=VkBlendFactor(dst);a.alphaBlendOp=VkBlendOp(op);
        ++rows;if(matches(p)){++hits;std::printf("%s %s\n",vs,fs);}
    }
    std::printf("%u rows, %u matches\n",rows,hits);
}
