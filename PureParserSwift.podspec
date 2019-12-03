Pod::Spec.new do |s|
  s.name                  = 'PureParserSwift'
  s.version               = '1.0'
  s.summary               = 'PurePraserSwift is a localization tool (wrapper over PureParser).'
  s.description           = <<-DESC
PureParser is a tool that was designed to simplify the process of adopting the localizable strings if many conditions could cause those strings to look in different ways.
                       DESC

  s.author                = { 'JivoSite' => 'info@jivosite.com' }
  s.homepage              = 'https://jivochat.com'
  s.license               = { :type => 'MIT', :file => 'LICENSE' }

  s.dependency            'PureParser'
  s.source                = { :git => 'https://github.com/bronenos/pure-parser.git', :branch => 'master' } #, :tag => s.version.to_s }
  s.source_files          = 'swift_wrapper/*.swift'

  s.ios.deployment_target = '10.0'
end
