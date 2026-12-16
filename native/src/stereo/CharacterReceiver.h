#pragma once
#include <vulkan/vulkan.h>
#include <cstring>
#include <vector>

namespace rdrvr::engine::characterreceiver {
// The character overlay multiplies collector alpha by the shadow comparison.
// Keep the draw and depth/stencil semantics, including alpha-tested geometry.
// Never match the atlas writers, the scene-wide sun pass or the normal prepass.
inline bool matches(const VkGraphicsPipelineCreateInfo& p) noexcept {
    if(p.stageCount!=2||!p.pStages||!p.pColorBlendState||!p.pRasterizationState||
       p.pRasterizationState->rasterizerDiscardEnable)return false;
    const auto& v=p.pStages[p.pStages[0].stage==VK_SHADER_STAGE_VERTEX_BIT?0:1];
    const auto& f=p.pStages[p.pStages[0].stage==VK_SHADER_STAGE_VERTEX_BIT?1:0];
    if(v.stage!=VK_SHADER_STAGE_VERTEX_BIT||f.stage!=VK_SHADER_STAGE_FRAGMENT_BIT||!v.pName||!f.pName||
       std::strcmp(v.pName,"VSCharacterShadowBlendSkinnedPacked")||
       (std::strcmp(f.pName,"PSCharacterShadowBlendRDR2")&&std::strcmp(f.pName,"PSCharacterShadowBlendAlphaRDR2")))return false;
    const auto& b=*p.pColorBlendState;
    if(b.logicOpEnable||b.attachmentCount!=1||!b.pAttachments)return false;
    const auto& a=b.pAttachments[0];
    return a.colorWriteMask==VK_COLOR_COMPONENT_A_BIT&&a.blendEnable&&a.alphaBlendOp==VK_BLEND_OP_ADD&&
           a.srcAlphaBlendFactor==VK_BLEND_FACTOR_ZERO&&a.dstAlphaBlendFactor==VK_BLEND_FACTOR_SRC_COLOR;
}
// Sun depth-only skinned casters in the D32 atlas. Preserve x/y, slope bias,
// opacity tests and draw order. Point lights have separate VSPointLight* stages.
inline bool caster(const VkGraphicsPipelineCreateInfo& p) noexcept {
    if(!p.pStages||!p.pRasterizationState||p.pRasterizationState->rasterizerDiscardEnable||
       !p.pDepthStencilState||!p.pDepthStencilState->depthTestEnable||!p.pDepthStencilState->depthWriteEnable||
       p.pDepthStencilState->depthCompareOp!=VK_COMPARE_OP_LESS_OR_EQUAL||
       (p.pColorBlendState&&p.pColorBlendState->attachmentCount))return false;
    if(auto d=p.pDynamicState)for(unsigned i=0;i<d->dynamicStateCount;++i)
        if(d->pDynamicStates[i]==VK_DYNAMIC_STATE_DEPTH_BIAS)return false;
    for(unsigned i=0;i<p.stageCount;++i){
        auto& st=p.pStages[i];if(st.stage!=VK_SHADER_STAGE_VERTEX_BIT||!st.pName)continue;
        return !std::strcmp(st.pName,"VSShadowDepthSkinnedPacked")||
               !std::strcmp(st.pName,"VSShadowDepthAlphaSkinnedPacked");
    }
    return false;
}
struct Batch {
    struct State {VkPipelineRasterizationStateCreateInfo raster;VkPipelineColorBlendStateCreateInfo blend;VkPipelineColorBlendAttachmentState attachment;};
    std::vector<VkGraphicsPipelineCreateInfo> infos;
    std::vector<State> states;
    // Only allocate for a matching batch. All pointers live through the synchronous create and twin calls.
    const VkGraphicsPipelineCreateInfo* prepare(const VkGraphicsPipelineCreateInfo* p,unsigned n,float bias=2048.f) noexcept {
        if(!p)return p;
        try{
            for(unsigned i=0;i<n;++i)if(matches(p[i])||(bias>0&&caster(p[i]))){
                if(infos.empty()){infos.assign(p,p+n);states.resize(n);}
                auto& s=states[i];
                if(caster(p[i])){
                    s.raster=*p[i].pRasterizationState;
                    if(!s.raster.depthBiasEnable){
                        s.raster.depthBiasConstantFactor=0;s.raster.depthBiasSlopeFactor=0;s.raster.depthBiasClamp=0;
                    }
                    s.raster.depthBiasEnable=VK_TRUE;
                    s.raster.depthBiasConstantFactor+=bias;
                    infos[i].pRasterizationState=&s.raster;
                    continue;
                }
                s.blend=*p[i].pColorBlendState;s.attachment=s.blend.pAttachments[0];
                s.attachment.colorWriteMask=0;s.blend.pAttachments=&s.attachment;infos[i].pColorBlendState=&s.blend;
            }
            return infos.empty()?p:infos.data();
        }catch(...){return p;}
    }
};
}
