Pod::Spec.new do |s|
  s.name                  = 'PureParserCocoa'
  s.version               = '1.0.0'
  s.summary               = 'PurePraserCocoa is a localization tool (wrapper over PureParser).'
  s.description           = <<-DESC
PureParser is a tool that was designed to simplify the process of adopting the localizable strings if many conditions could cause those strings to look in different ways.
                       DESC

  s.author                = { 'JivoSite' => 'info@jivosite.com' }
  s.homepage              = 'https://jivochat.com'
  s.license               = { :type => 'MIT', :file => 'LICENSE' }

  s.dependency            'PureParser'
  s.source                = { :git => 'https://github.com/bronenos/pure-parser-cocoa.git', :branch => 'master' } #, :tag => s.version.to_s }
  s.source_files          = 'swift_wrapper/*.swift', 'c_wrapper/pure_parser.h'

  s.ios.deployment_target = '10.0'
  s.pod_target_xcconfig = {
    'APPLICATION_EXTENSION_API_ONLY' => 'YES'
  }
end
