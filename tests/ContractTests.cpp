#include "PluginProcessor.h"
#include "testing/Processor.h"

static void scenario(DistMultiplyProcessor&) {}

int main(int argc, char** argv)
{
    return kit::tests<DistMultiplyProcessor>(argc, argv, scenario);
}
