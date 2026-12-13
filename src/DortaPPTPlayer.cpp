#include "FFGLSDK.h"
#include <string>

class DortaPPTPlayer : public CFFGLPlugin
{
private:
    std::string filePath;
    int currentSlide = 0;

public:
    DortaPPTPlayer()
    {
        SetMinInputs(0);
        SetMaxInputs(0);

        SetFileParamInfo(
            0, "PowerPoint",
            {"ppt", "pptx"}, ""
        );

        SetParamInfo(
            1, "Next Slide",
            FF_TYPE_EVENT, 0.0f
        );

        SetParamInfo(
            2, "Previous Slide",
            FF_TYPE_EVENT, 0.0f
        );

        SetParamInfo(
            3, "Restart",
            FF_TYPE_EVENT, 0.0f
        );
    }

    FFResult SetTextParameter(
        unsigned int index,
        const char* value) override
    {
        if (index != 0)
            return FF_FAIL;

        filePath = value ? value : "";
        currentSlide = 0;

        return FF_SUCCESS;
    }

    char* GetTextParameter(
        unsigned int index) override
    {
        if (index == 0)
            return filePath.data();

        return nullptr;
    }

    FFResult SetFloatParameter(
        unsigned int index,
        float value) override
    {
        if (value <= 0.0f)
            return FF_SUCCESS;

        switch (index)
        {
            case 1:
                currentSlide++;
                break;

            case 2:
                if (currentSlide > 0)
                    currentSlide--;
                break;

            case 3:
                currentSlide = 0;
                break;

            default:
                return FF_FAIL;
        }

        return FF_SUCCESS;
    }

    float GetFloatParameter(
        unsigned int index) override
    {
        return 0.0f;
    }

    FFResult InitGL(
        const FFGLViewportStruct* vp) override
    {
        return CFFGLPlugin::InitGL(vp);
    }

    FFResult ProcessOpenGL(
        ProcessOpenGLStruct* pGL) override
    {
        return FF_SUCCESS;
    }

    FFResult DeInitGL() override
    {
        return FF_SUCCESS;
    }
};

static CFFGLPluginInfo PluginInfo(
    PluginFactory<DortaPPTPlayer>,
    "DPPT",
    "Dorta PPT Player",
    2, 2,
    1, 0,
    FF_SOURCE,
    "PowerPoint Player",
    "Developed by Thiago Dorta"
);
