#include "Nelson/Nelson.h"

using namespace Nelson;
using namespace ImGui;

class ExampleLayer : public Layer
{
public:
	void OnUIRender() override
	{
		Begin("Sandbox");
		Text("Salut din Nelson!");
		if (Button("Apasa-ma"))
			m_Clicks++;
		SameLine();
		Text("Apasat de %d ori", m_Clicks);
		End();
	}

private:
	int m_Clicks = 0;
};

Application* Nelson::CreateApplication()
{
	ApplicationSpecification spec;
	spec.Name = "Sandbox";

	Application* app = new Application(spec);
	app->PushLayer<ExampleLayer>();
	return app;
}